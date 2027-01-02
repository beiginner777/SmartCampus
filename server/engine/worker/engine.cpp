#include "engine.h"

#include "binder/binder.h"
#include "internal_msg.grpc.pb.h"
#include "logger.h"

#include <grpcpp/grpcpp.h>

#include <chrono>
#include <stdexcept>
#include <utility>

#include "rpc/internal_service_impl.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

namespace workernode {

Engine::Engine(std::string listen_addr, std::string script_dir, Context ctx, int rpc_thread_count)
    : listen_addr_(std::move(listen_addr)),
      script_dir_(std::move(script_dir)),
      ctx_(std::move(ctx)),
      rpc_client_([this](uint32_t id, const std::string& payload) { on_rpc_response(id, payload); },
                  rpc_thread_count) {}

Engine::~Engine() {
    stop();
    if (lua_) {
        lua_close(lua_);
        lua_ = nullptr;
    }
}

void Engine::init_lua() {
    lua_ = luaL_newstate();
    if (!lua_) {
        throw std::runtime_error("luaL_newstate failed");
    }
    luaL_openlibs(lua_);

    ctx_.rpc_client = &rpc_client_;
    ctx_.rpc_callbacks = &rpc_callbacks_;
    ctx_.timer = &timer_mgr_;

    bind_all(lua_, ctx_);

    load_node_routes();

    std::string script = script_dir_ + "/preload.lua";
    if (luaL_loadfile(lua_, script.c_str()) != 0 ||
        lua_pcall(lua_, 0, 0, 0) != 0) {
        std::string err = lua_tostring(lua_, -1) ? lua_tostring(lua_, -1) : "unknown";
        lua_pop(lua_, 1);
        lua_close(lua_);
        lua_ = nullptr;
        throw std::runtime_error("load script failed: " + err);
    }

    lua_getglobal(lua_, "start_smart_campus");
    if (lua_isfunction(lua_, -1)) {
        if (lua_pcall(lua_, 0, 0, 0) != 0) {
            LOG_ERROR("start_smart_campus failed: {}", lua_tostring(lua_, -1));
            lua_pop(lua_, 1);  // 失败时栈上残留错误消息，弹掉
        }
        // 成功时 lua_pcall 已弹出函数，栈平衡
    } else {
        lua_pop(lua_, 1);  // 不是函数，弹掉 getglobal 压的值
    }
}

std::string Engine::rpc_call(const std::string& method, uint32_t request_id, const std::string& payload) {
    std::lock_guard<std::mutex> lock(lua_mutex_);
    if (!lua_) {
        return "";
    }
    lua_getglobal(lua_, "onNetData");
    if (!lua_isfunction(lua_, -1)) {
        lua_pop(lua_, 1);
        return "";
    }
    lua_pushstring(lua_, method.c_str());
    lua_pushinteger(lua_, static_cast<lua_Integer>(request_id));
    lua_pushlstring(lua_, payload.data(), payload.size());
    std::string result;
    if (lua_pcall(lua_, 3, 1, 0) != 0) {
        LOG_ERROR("engine: rpc_call failed: {}", lua_tostring(lua_, -1));
        lua_pop(lua_, 1);
        return "";
    }
    const char* r = lua_tostring(lua_, -1);
    if (r) {
        result = r;
    }
    lua_pop(lua_, 1);
    return result;
}

void Engine::on_rpc_response(uint32_t request_id, const std::string& payload) {
    std::lock_guard<std::mutex> lock(lua_mutex_);
    if (!lua_) {
        return;
    }
    auto it = rpc_callbacks_.find(request_id);
    if (it == rpc_callbacks_.end()) {
        return;  // fire-and-forget，没登记 callback
    }
    lua_rawgeti(lua_, LUA_REGISTRYINDEX, it->second);
    lua_pushlstring(lua_, payload.data(), payload.size());
    if (lua_pcall(lua_, 1, 0, 0) != 0) {
        LOG_ERROR("engine: on_rpc_response failed: {}", lua_tostring(lua_, -1));
        lua_pop(lua_, 1);
    }
    luaL_unref(lua_, LUA_REGISTRYINDEX, it->second);
    rpc_callbacks_.erase(it);
}

void Engine::load_node_routes() {
    if (luaL_dofile(lua_, "logic/base/node.lua") != 0) {
        LOG_ERROR("load node.lua failed: {}", lua_tostring(lua_, -1));
        lua_pop(lua_, 1);
        return;
    }
    lua_getglobal(lua_, "NODES");
    if (!lua_istable(lua_, -1)) {
        lua_pop(lua_, 1);
        return;
    }
    lua_pushnil(lua_);
    while (lua_next(lua_, -2) != 0) {
        const char* name = lua_tostring(lua_, -2);  // 节点名
        lua_getfield(lua_, -1, "host");
        const char* host = lua_tostring(lua_, -1);
        lua_pop(lua_, 1);
        lua_getfield(lua_, -1, "port");
        uint16_t port = static_cast<uint16_t>(lua_tointeger(lua_, -1));
        lua_pop(lua_, 1);
        if (name && host) {
            rpc_client_.add_node(name, host, port);
        }
        lua_pop(lua_, 1);  // 弹值
    }
    lua_pop(lua_, 1);  // 弹 NODES
}

void Engine::run() {
    init_lua();

    // 启动定时线程（init_lua 后 lua_ 与 luaOnceCB/luaMultiCB 已就绪）
    timer_running_ = true;
    timer_thread_ = std::thread(&Engine::timer_loop, this);

    grpc::ServerBuilder builder;
    builder.AddListeningPort(listen_addr_, grpc::InsecureServerCredentials());
    builder.RegisterService(new InternalServiceImpl(this));  // 所有权交给 grpc Server
    server_ = builder.BuildAndStart();
    if (!server_) {
        throw std::runtime_error("gRPC server start failed: " + listen_addr_);
    }
    LOG_INFO("worker engine listening on {}", listen_addr_);
    server_->Wait();
}

void Engine::stop() {
    if (server_) {
        server_->Shutdown();
    }
    timer_running_ = false;
    if (timer_thread_.joinable()) {
        timer_thread_.join();
    }
}

void Engine::timer_loop() {
    using namespace std::chrono;
    while (timer_running_) {
        std::this_thread::sleep_for(milliseconds(100));
        auto due = timer_mgr_.tick();
        if (due.empty()) {
            continue;
        }
        std::lock_guard<std::mutex> lock(lua_mutex_);
        if (!lua_) {
            continue;
        }
        for (auto& [id, is_multi] : due) {
            const char* cb = is_multi ? "luaMultiCB" : "luaOnceCB";
            lua_getglobal(lua_, cb);
            if (!lua_isfunction(lua_, -1)) {
                lua_pop(lua_, 1);
                continue;
            }
            lua_pushinteger(lua_, static_cast<lua_Integer>(id));
            if (lua_pcall(lua_, 1, 0, 0) != 0) {
                LOG_ERROR("engine: {} failed: {}", cb, lua_tostring(lua_, -1));
                lua_pop(lua_, 1);
            }
        }
    }
}

}  // namespace workernode
