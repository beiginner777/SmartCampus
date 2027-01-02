#pragma once

namespace common {
class RedisPool;
class PgPool;
class TimerManager;
}

namespace agentnode {

class RpcClient;

// agent 节点的引擎上下文：binder 通过这些能力给 Lua 提供服务。
// redis（坐标+格子索引）、pg（查用户信息 nickname/icon）、rpc（下行）。
struct Context {
    common::RedisPool* redis = nullptr;
    common::PgPool* pg = nullptr;
    RpcClient* rpc = nullptr;
    common::TimerManager* timer = nullptr;
};

}  // namespace agentnode
