#include "gateway_grpc_client.h"

#include "logger.h"

#include <grpcpp/grpcpp.h>

#include <utility>

namespace auth {

namespace {
constexpr size_t kPoolSize = 2;  // 每个 peer 的连接池大小（gRPC channel 多路复用，不需要太多）
}  // namespace

void GatewayGrpcClient::KickUser(const std::string& addr, uint32_t uid, const std::string& reason) {
    Pool* pool = get_or_create_pool(addr);
    auto stub = pool->acquire();
    gatewayrpc::KickUserRequest req;
    req.set_uid(uid);
    req.set_reason(reason);
    gatewayrpc::KickUserResponse resp;
    grpc::ClientContext ctx;
    grpc::Status status = stub->KickUser(&ctx, req, &resp);
    pool->release(std::move(stub));
    if (status.ok()) {
        LOG_INFO("gRPC 踢人成功 uid={} gateway={}", uid, addr);
    } else {
        LOG_WARN("gRPC 踢人失败 uid={} gateway={}: {}", uid, addr, status.error_message());
    }
}

GatewayGrpcClient::Pool* GatewayGrpcClient::get_or_create_pool(const std::string& addr) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = pools_.find(addr);
    if (it != pools_.end()) {
        return it->second.get();
    }
    // 懒加载：第一次踢该 peer 才建池（channel 建立是低频操作，锁内创建可接受）
    auto factory = [addr]() {
        auto channel = grpc::CreateChannel(addr, grpc::InsecureChannelCredentials());
        return gatewayrpc::GatewayControl::NewStub(channel);
    };
    auto pool = std::make_unique<Pool>(kPoolSize, factory);
    auto* raw = pool.get();
    pools_[addr] = std::move(pool);
    return raw;
}

}  // namespace auth
