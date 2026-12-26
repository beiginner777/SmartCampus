#pragma once

namespace common {
class RedisPool;
}

namespace agentnode {

class RpcClient;

// agent 节点的引擎上下文：binder 通过这些能力给 Lua 提供服务。
// agent 只做软状态在线业务（坐标/AOI），只需要 redis（坐标+格子索引）和 rpc（下行）。
struct Context {
    common::RedisPool* redis = nullptr;
    RpcClient* rpc = nullptr;
};

}  // namespace agentnode
