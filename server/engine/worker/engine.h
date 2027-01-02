#pragma once

#include <atomic>
#include <cstdint>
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

namespace workernode {

// worker 节点引擎：Lua VM + gRPC Server(NodeService) + 服务间 RPC
// worker 只收服务间 RPC（main 下发落库/风控任务），不收客户端消息，故无 dispatch / handle_http。
class Engine {
public:
    Engine(std::string listen_addr, std::string script_dir, Context ctx, int rpc_thread_count = 4);
    ~Engine();

    // 创建 Lua VM + 绑定 + 加载 preload.lua + 调用 start_smart_campus
    void init_lua();
    // 服务间 RPC：处理收到的请求（worker 是服务端），持锁调 Lua onNetData，返回结果
    std::string rpc_call(const std::string& method, uint32_t request_id, const std::string& payload);
    // 服务间 RPC：处理收到的回包（worker 是客户端），持锁调 callback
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
    std::mutex lua_mutex_;  // Lua VM 非线程安全，串行化 rpc_call / on_rpc_response
    std::unordered_map<uint32_t, int> rpc_callbacks_;  // request_id -> luaL_ref
    common::RpcClient rpc_client_;
    common::TimerManager timer_mgr_;
    std::thread timer_thread_;
    std::atomic<bool> timer_running_{false};
};

}  // namespace workernode
