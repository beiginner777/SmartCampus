#pragma once

#include <memory>
#include <string>

#include "internal_msg.grpc.pb.h"

namespace agentnode {

// 下行 gRPC 客户端接口：业务节点经 gate 向客户端下发消息
// 抽象成接口便于单元测试用 mock 替换
class RpcClient {
public:
    virtual ~RpcClient() = default;

    // 按连接单播（响应某个客户端请求）
    virtual void send_to(const std::string& conn_id, uint32_t msg_type,
                         uint32_t seq, const std::string& body) = 0;
    // 按 uid 广播（推送给某个用户，gate 按 uid 找连接）
    virtual void send_to_uid(uint32_t uid, uint32_t msg_type,
                             uint32_t seq, const std::string& body) = 0;
};

// 真实实现：gRPC 调 GatewayService.SendToClient（gate 是 GatewayService 服务端）
class GatewayClient : public RpcClient {
public:
    explicit GatewayClient(std::string gate_addr);

    void send_to(const std::string& conn_id, uint32_t msg_type,
                 uint32_t seq, const std::string& body) override;
    void send_to_uid(uint32_t uid, uint32_t msg_type,
                     uint32_t seq, const std::string& body) override;

private:
    std::unique_ptr<smartcampus::internal::GatewayService::Stub> stub_;
};

}  // namespace agentnode
