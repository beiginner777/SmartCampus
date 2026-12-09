#pragma once

#include "grpc_conn_pool.h"

#include "gateway.grpc.pb.h"
#include "gateway.pb.h"

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

namespace auth {

// AuthServer 侧调用 Gateway 控制面的 gRPC 客户端。
// 按 peer 网关地址缓存连接池，复用 channel/stub——gRPC channel 本身多路复用（一个 channel 可并发多个 RPC），
// 连接池的价值在于「按 peer 缓存 channel、避免每次 CreateChannel 的 TCP 握手」，而非开一堆连接。
// 后续需要调 Gateway 的其它 RPC 时，在这个类上继续加方法即可。
class GatewayGrpcClient {
public:
    // 踢掉 addr 对应网关上的 uid 连接（异地互踢）
    void KickUser(const std::string& addr, uint32_t uid, const std::string& reason);

private:
    using Stub = gatewayrpc::GatewayControl::Stub;
    using Pool = common::GrpcConnPool<Stub>;

    Pool* get_or_create_pool(const std::string& addr);

    std::unordered_map<std::string, std::unique_ptr<Pool>> pools_;
    std::mutex mutex_;
};

}  // namespace auth
