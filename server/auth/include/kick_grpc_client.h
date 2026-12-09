#pragma once

#include "grpc_conn_pool.h"

#include "gateway.grpc.pb.h"
#include "gateway.pb.h"

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

namespace auth {

// gRPC 客户端：按 peer 网关地址缓存连接池，复用 channel/stub 踢人（异地互踢）。
class KickGrpcClient {
public:
    // 踢掉 addr 对应网关上的 uid 连接
    void KickUser(const std::string& addr, uint32_t uid, const std::string& reason);

private:
    using Stub = gatewayrpc::GatewayControl::Stub;
    using Pool = common::GrpcConnPool<Stub>;

    Pool* get_or_create_pool(const std::string& addr);

    std::unordered_map<std::string, std::unique_ptr<Pool>> pools_;
    std::mutex mutex_;
};

}  // namespace auth
