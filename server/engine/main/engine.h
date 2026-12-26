#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "context.h"

struct lua_State;

namespace grpc {
class Server;
}

namespace mainnode {

// main 节点引擎：Lua VM + gRPC Server(MainService) + 协议分发 + HTTP 登录
class Engine {
public:
    Engine(std::string listen_addr, std::string script_dir, Context ctx);
    ~Engine();

    // 创建 Lua VM + 绑定 + 加载 init.lua + 调用 startGame
    void init_lua();
    // 把一条客户端消息分发给 Lua 的 __ProtocolMessageDispatch
    void dispatch(const std::string& conn_id, uint32_t uid, uint32_t seq,
                  uint32_t msg_type, const std::string& body);
    // 处理 HTTP 登录/注册：调 Lua 的 __handle_http，返回 code, body
    void handle_http(const std::string& path,
                     const std::map<std::string, std::string>& params,
                     int* code, std::string* body);

    // 启动 gRPC Server 并阻塞等待
    void run();
    void stop();

private:
    std::string listen_addr_;
    std::string script_dir_;
    Context ctx_;
    lua_State* lua_ = nullptr;
    std::unique_ptr<grpc::Server> server_;
    std::mutex lua_mutex_;  // Lua VM 非线程安全，串行化 dispatch / handle_http
};

}  // namespace mainnode
