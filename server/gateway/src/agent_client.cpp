#include "agent_client.h"

#include "logger.h"

#include <grpcpp/grpcpp.h>

#include <utility>

namespace gateway {

AgentClient::AgentClient(std::string agent_addr) {
    auto channel = grpc::CreateChannel(std::move(agent_addr), grpc::InsecureChannelCredentials());
    stub_ = smartcampus::internal::AgentService::NewStub(channel);
}

void AgentClient::forward(const std::string& conn_id, uint32_t uid, uint32_t seq,
                          uint32_t msg_type, const std::string& body) {
    smartcampus::internal::ForwardMessageRequest req;
    req.set_conn_id(conn_id);
    req.set_uid(uid);
    req.set_seq(seq);
    req.set_msg_type(msg_type);
    req.set_body(body);

    smartcampus::internal::ForwardMessageResponse resp;
    grpc::ClientContext ctx;
    grpc::Status st = stub_->ForwardMessage(&ctx, req, &resp);
    if (!st.ok()) {
        LOG_WARN("转发 agent 失败: {}", st.error_message());
    }
}

}  // namespace gateway
