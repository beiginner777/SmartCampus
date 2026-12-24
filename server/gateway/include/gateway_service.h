#pragma once

#include "internal_msg.grpc.pb.h"

namespace gateway {

class TcpServer;

// gate 的 GatewayService：接收 main 的下行请求（SendToClient），按 conn_id 发给客户端
class GatewayService final : public smartcampus::internal::GatewayService::Service {
public:
    explicit GatewayService(TcpServer& tcp) : tcp_(tcp) {}

    grpc::Status SendToClient(grpc::ServerContext*,
                              const smartcampus::internal::SendToClientRequest* request,
                              smartcampus::internal::SendToClientResponse* response) override;

private:
    TcpServer& tcp_;
};

}  // namespace gateway
