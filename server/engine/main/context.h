#pragma once

#include <cstdint>
#include <unordered_map>

namespace common {
class PgPool;
class RedisPool;
class JwtAuth;
class RpcClient;  // 服务间 RPC 客户端（common/rpc_client.h）
class TimerManager;
}

namespace mainnode {

class RpcClient;  // 下行 GatewayClient（engine/main/rpc/gateway_client.h）

// main 节点的引擎上下文：binder 通过这些能力给 Lua 提供服务。
// pg/redis/jwt 由 main 启动时注入；rpc 用于 send_to 下行；
// rpc_client/rpc_callbacks 由引擎 init_lua 时注入（服务间 RPC）。
struct Context {
    common::PgPool* pg = nullptr;
    common::RedisPool* redis = nullptr;
    common::JwtAuth* jwt = nullptr;
    RpcClient* rpc = nullptr;
    common::RpcClient* rpc_client = nullptr;                  // 服务间 RPC 客户端
    std::unordered_map<uint32_t, int>* rpc_callbacks = nullptr;  // request_id -> luaL_ref
    common::TimerManager* timer = nullptr;
};

}  // namespace mainnode
