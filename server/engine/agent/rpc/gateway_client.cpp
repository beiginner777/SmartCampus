#include "gateway_client.h"

#include "logger.h"

#include <grpcpp/grpcpp.h>

namespace agentnode {

GatewayClient::GatewayClient(std::string gate_addr) {
    auto channel = grpc::CreateChannel(std::move(gate_addr), grpc::InsecureChannelCredentials());
    stub_ = smartcampus::internal::GatewayService::NewStub(channel);
}

void GatewayClient::send_to(const std::string& conn_id, uint32_t msg_type,
                            uint32_t seq, const std::string& body) {
    smartcampus::internal::SendToClientRequest req;
    req.set_conn_id(conn_id);
    req.set_msg_type(msg_type);
    req.set_seq(seq);
    req.set_body(body);

    smartcampus::internal::SendToClientResponse resp;
    grpc::ClientContext ctx;
    grpc::Status st = stub_->SendToClient(&ctx, req, &resp);
    if (!st.ok()) {
        LOG_WARN("send_to failed: {}", st.error_message());
    }
}

void GatewayClient::send_to_uid(uint32_t uid, uint32_t msg_type,
                                uint32_t seq, const std::string& body) {
    smartcampus::internal::SendToClientRequest req;
    req.set_uid(uid);
    req.set_msg_type(msg_type);
    req.set_seq(seq);
    req.set_body(body);

    smartcampus::internal::SendToClientResponse resp;
    grpc::ClientContext ctx;
    grpc::Status st = stub_->SendToClient(&ctx, req, &resp);
    if (!st.ok()) {
        LOG_WARN("send_to_uid failed: {}", st.error_message());
    }
}

}  // namespace agentnode
