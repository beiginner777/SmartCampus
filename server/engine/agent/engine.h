#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "context.h"
#include "timer_manager.h"

struct lua_State;

namespace grpc {
class Server;
}

namespace agentnode {

// agent 节点引擎：Lua VM + gRPC Server(AgentService) + 协议分发（坐标上报 / AOI）
class Engine {
public:
    Engine(std::string listen_addr, std::string script_dir, Context ctx);
    ~Engine();

    // 创建 Lua VM + 绑定 + 加载 preload.lua + 调用 start_smart_campus
    void init_lua();
    // 把一条客户端消息分发给 Lua 的 __ProtocolMessageDispatch
    void dispatch(const std::string& conn_id, uint32_t uid, uint32_t seq,
                  uint32_t msg_type, const std::string& body);

    // 启动 gRPC Server 并阻塞等待
    void run();
    void stop();

private:
    void timer_loop();  // 定时线程：每 100ms tick，到期回调 luaOnceCB/luaMultiCB

    std::string listen_addr_;
    std::string script_dir_;
    Context ctx_;
    lua_State* lua_ = nullptr;
    std::unique_ptr<grpc::Server> server_;
    std::mutex lua_mutex_;  // Lua VM 非线程安全，串行化 dispatch
    common::TimerManager timer_mgr_;
    std::thread timer_thread_;
    std::atomic<bool> timer_running_{false};
};

}  // namespace agentnode
