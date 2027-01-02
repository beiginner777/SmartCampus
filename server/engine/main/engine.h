#pragma once

#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>

#include "context.h"
#include "rpc_client.h"
#include "timer_manager.h"

struct lua_State;

namespace grpc {
class Server;
}

namespace mainnode {

// main 节点引擎：Lua VM + gRPC Server(MainService + NodeService) + 协议分发 + HTTP 登录 + 服务间 RPC
class Engine {
public:
    Engine(std::string listen_addr, std::string script_dir, Context ctx, int rpc_thread_count = 4);
    ~Engine();

    // 创建 Lua VM + 绑定 + 加载 preload.lua + 调用 start_smart_campus
    void init_lua();
    // 把一条客户端消息分发给 Lua 的 __ProtocolMessageDispatch
    void dispatch(const std::string& conn_id, uint32_t uid, uint32_t seq,
                  uint32_t msg_type, const std::string& body);
    // 处理 HTTP 登录/注册：调 Lua 的 __ProtocolMessageDispatch，返回 code, body
    void handle_http(const std::string& path,
                     const std::map<std::string, std::string>& params,
                     int* code, std::string* body);

    // 服务间 RPC：处理收到的请求（本节点是服务端），持锁调 Lua onNetData，返回结果
    std::string rpc_call(const std::string& method, uint32_t request_id, const std::string& payload);
    // 服务间 RPC：处理收到的回包（本节点是客户端），持锁调 callback
    void on_rpc_response(uint32_t request_id, const std::string& payload);

    // 启动 gRPC Server 并阻塞等待
    void run();
    void stop();

private:
    void load_node_routes();  // 加载 node.lua，读 NODES 注册 RPC 节点路由
    void timer_loop();  // 定时线程：每 100ms tick，到期回调 luaOnceCB/luaMultiCB

    std::string listen_addr_;
    std::string script_dir_;
    Context ctx_;
    lua_State* lua_ = nullptr;
    std::unique_ptr<grpc::Server> server_;
    std::mutex lua_mutex_;  // Lua VM 非线程安全，串行化 dispatch / handle_http / rpc
    // rpc_client_ 最后析构（pool_ 内部先 stop + join 在途任务，保证 callbacks_ 释放前任务已执行完）
    std::unordered_map<uint32_t, int> rpc_callbacks_;  // request_id -> luaL_ref
    common::RpcClient rpc_client_;
    common::TimerManager timer_mgr_;
    std::thread timer_thread_;
    std::atomic<bool> timer_running_{false};
};

}  // namespace mainnode
