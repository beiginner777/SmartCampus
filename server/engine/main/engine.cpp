#include "engine.h"

#include "binder/binder.h"
#include "internal_msg.grpc.pb.h"
#include "logger.h"

#include <grpcpp/grpcpp.h>

#include <map>
#include <stdexcept>
#include <utility>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

namespace mainnode {

namespace {

// MainService 服务实现：接收 gate 转发，转调 Engine::dispatch / handle_http
class MainServiceImpl final : public smartcampus::internal::MainService::Service {
public:
    explicit MainServiceImpl(Engine* engine) : engine_(engine) {}

    grpc::Status ForwardMessage(grpc::ServerContext*,
                                const smartcampus::internal::ForwardMessageRequest* req,
                                smartcampus::internal::ForwardMessageResponse* resp) override {
        engine_->dispatch(req->conn_id(), req->uid(), req->seq(),
                          req->msg_type(), req->body());
        resp->set_code(0);
        return grpc::Status::OK;
    }

    grpc::Status HandleHttp(grpc::ServerContext*,
                            const smartcampus::internal::HttpRequest* req,
                            smartcampus::internal::HttpResponse* resp) override {
        int code = 0;
        std::string body;
        std::map<std::string, std::string> params;
        for (const auto& kv : req->params()) {
            params[kv.first] = kv.second;
        }
        engine_->handle_http(req->path(), params, &code, &body);
        resp->set_code(code);
        resp->set_body(body);
        return grpc::Status::OK;
    }

private:
    Engine* engine_;
};

// NodeService 服务实现：服务间 RPC，收到请求转调 Engine::rpc_call
class NodeServiceImpl final : public smartcampus::internal::NodeService::Service {
public:
    explicit NodeServiceImpl(Engine* engine) : engine_(engine) {}

    grpc::Status Call(grpc::ServerContext*,
                      const smartcampus::internal::RpcRequest* req,
                      smartcampus::internal::RpcResponse* resp) override {
        std::string result = engine_->rpc_call(req->method(), req->request_id(), req->payload());
        resp->set_request_id(req->request_id());
        resp->set_payload(result);
        return grpc::Status::OK;
    }

private:
    Engine* engine_;
};

}  // namespace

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

void Engine::dispatch(const std::string& conn_id, uint32_t uid, uint32_t seq,
                      uint32_t msg_type, const std::string& body) {
    std::lock_guard<std::mutex> lock(lua_mutex_);
    LOG_INFO("收到gate节点的TCP请求：{}", body.c_str());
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

void Engine::handle_http(const std::string& path,
                         const std::map<std::string, std::string>& params,
                         int* code, std::string* body) {
    std::string json = "";
    for (auto& [k,v] : params) {
        json += (k + ":" + v + " ");
    }
    LOG_INFO("收到gate节点的HTTP请求：path={}, body={}",path, json);
    std::lock_guard<std::mutex> lock(lua_mutex_);
    if (!lua_) {
        *code = 5;
        *body = "{\"msg\":\"engine not ready\"}";
        return;
    }
    lua_getglobal(lua_, "__ProtocolMessageDispatch");
    if (!lua_isfunction(lua_, -1)) {
        lua_pop(lua_, 1);
        *code = 5;
        *body = "{\"msg\":\"__ProtocolMessageDispatch not found\"}";
        return;
    }
    lua_pushstring(lua_, path.c_str());
    lua_newtable(lua_);  // params table
    for (const auto& kv : params) {
        lua_pushstring(lua_, kv.second.c_str());
        lua_setfield(lua_, -2, kv.first.c_str());
    }
    if (lua_pcall(lua_, 2, 2, 0) != 0) {
        LOG_ERROR("handle_http failed: {}", lua_tostring(lua_, -1));
        lua_pop(lua_, 1);
        *code = 5;
        *body = "{\"msg\":\"lua error\"}";
        return;
    }
    *code = static_cast<int>(lua_tointeger(lua_, -2));
    const char* b = lua_tostring(lua_, -1);
    *body = b ? b : "";
    lua_pop(lua_, 2);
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

    grpc::ServerBuilder builder;
    builder.AddListeningPort(listen_addr_, grpc::InsecureServerCredentials());
    builder.RegisterService(new MainServiceImpl(this));  // 所有权交给 grpc Server
    builder.RegisterService(new NodeServiceImpl(this));  // 服务间 RPC
    server_ = builder.BuildAndStart();
    if (!server_) {
        throw std::runtime_error("gRPC server start failed: " + listen_addr_);
    }
    LOG_INFO("main engine listening on {}", listen_addr_);
    server_->Wait();
}

void Engine::stop() {
    if (server_) {
        server_->Shutdown();
    }
}

}  // namespace mainnode
