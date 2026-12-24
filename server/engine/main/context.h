#pragma once

namespace common {
class PgPool;
class RedisPool;
class JwtAuth;
}

namespace mainnode {

class RpcClient;

// main 节点的引擎上下文：binder 通过这些能力给 Lua 提供服务。
// pg/redis/jwt 由 main 启动时注入；rpc 用于 send_to 下行。
struct Context {
    common::PgPool* pg = nullptr;
    common::RedisPool* redis = nullptr;
    common::JwtAuth* jwt = nullptr;
    RpcClient* rpc = nullptr;
};

}  // namespace mainnode
