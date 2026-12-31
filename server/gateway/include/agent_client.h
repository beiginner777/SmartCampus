#pragma once

#include "internal_msg.grpc.pb.h"

#include <memory>
#include <string>

namespace gateway {

// gate 调 agent 的 gRPC 客户端：把客户端坐标上报转发给 agent（AgentService.ForwardMessage）
class AgentClient {
public:
    explicit AgentClient(std::string agent_addr);

    void forward(const std::string& conn_id, uint32_t uid, uint32_t seq,
                 uint32_t msg_type, const std::string& body);

private:
    std::unique_ptr<smartcampus::internal::AgentService::Stub> stub_;
};

}  // namespace gateway
