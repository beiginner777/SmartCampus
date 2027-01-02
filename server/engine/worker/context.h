#pragma once

#include <cstdint>
#include <unordered_map>

namespace common {
class PgPool;
class RedisPool;
class RpcClient;  // 服务间 RPC 客户端（common/rpc_client.h）
class TimerManager;
}

namespace workernode {

// worker 节点的引擎上下文：binder 通过这些能力给 Lua 提供服务。
// pg 用于异步落库（考勤记录等）；redis 用于风控/缓存；
// rpc_client/rpc_callbacks 由引擎 init_lua 时注入（服务间 RPC）。
struct Context {
    common::PgPool* pg = nullptr;
    common::RedisPool* redis = nullptr;
    common::RpcClient* rpc_client = nullptr;
    std::unordered_map<uint32_t, int>* rpc_callbacks = nullptr;  // request_id -> luaL_ref
    common::TimerManager* timer = nullptr;
};

}  // namespace workernode
