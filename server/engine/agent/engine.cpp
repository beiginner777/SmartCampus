#include "engine.h"

#include "binder/binder.h"
#include "internal_msg.grpc.pb.h"
#include "logger.h"

#include <grpcpp/grpcpp.h>

#include <chrono>
#include <stdexcept>
#include <utility>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

namespace agentnode {

namespace {

// AgentService 服务实现：接收 gate 转发，转调 Engine::dispatch
class AgentServiceImpl final : public smartcampus::internal::AgentService::Service {
public:
    explicit AgentServiceImpl(Engine* engine) : engine_(engine) {}

    grpc::Status ForwardMessage(grpc::ServerContext*,
                                const smartcampus::internal::ForwardMessageRequest* req,
                                smartcampus::internal::ForwardMessageResponse* resp) override {
        engine_->dispatch(req->conn_id(), req->uid(), req->seq(),
                          req->msg_type(), req->body());
        resp->set_code(0);
        return grpc::Status::OK;
    }

private:
    Engine* engine_;
};

}  // namespace

Engine::Engine(std::string listen_addr, std::string script_dir, Context ctx)
    : listen_addr_(std::move(listen_addr)),
      script_dir_(std::move(script_dir)),
      ctx_(std::move(ctx)) {}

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

    ctx_.timer = &timer_mgr_;

    bind_all(lua_, ctx_);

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

void Engine::dispatch(const std::string& conn_id, uint32_t uid, uint32_t seq,
                      uint32_t msg_type, const std::string& body) {
    std::lock_guard<std::mutex> lock(lua_mutex_);
    LOG_INFO("收到gate节点的请求：{}", body.c_str());
    if (!lua_) {
        return;
    }
    lua_getglobal(lua_, "__ProtocolMessageDispatch");
    if (!lua_isfunction(lua_, -1)) {
        LOG_ERROR("engine: __ProtocolMessageDispatch not found");
        lua_pop(lua_, 1);
        return;
    }
    lua_pushinteger(lua_, static_cast<lua_Integer>(msg_type));  // 参数 1: msg_id
    lua_pushstring(lua_, conn_id.c_str());
    lua_pushinteger(lua_, static_cast<lua_Integer>(uid));
    lua_pushinteger(lua_, static_cast<lua_Integer>(seq));
    lua_pushlstring(lua_, body.data(), body.size());
    if (lua_pcall(lua_, 5, 0, 0) != 0) {
        LOG_ERROR("engine: dispatch failed: {}", lua_tostring(lua_, -1));
        lua_pop(lua_, 1);  // 失败时栈上残留错误消息，弹掉
    }
    // 成功时 lua_pcall 已弹出函数和参数，栈平衡，无需额外弹
}

void Engine::run() {
    init_lua();

    // 启动定时线程（init_lua 后 lua_ 与 luaOnceCB/luaMultiCB 已就绪）
    timer_running_ = true;
    timer_thread_ = std::thread(&Engine::timer_loop, this);

    grpc::ServerBuilder builder;
    builder.AddListeningPort(listen_addr_, grpc::InsecureServerCredentials());
    builder.RegisterService(new AgentServiceImpl(this));  // 所有权交给 grpc Server
    server_ = builder.BuildAndStart();
    if (!server_) {
        throw std::runtime_error("gRPC server start failed: " + listen_addr_);
    }
    LOG_INFO("agent engine listening on {}", listen_addr_);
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

}  // namespace agentnode
