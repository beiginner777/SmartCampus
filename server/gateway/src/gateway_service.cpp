#include "gateway_service.h"

#include "logger.h"
#include "tcp_server.h"

namespace gateway {

grpc::Status GatewayService::SendToClient(
    grpc::ServerContext*,
    const smartcampus::internal::SendToClientRequest* request,
    smartcampus::internal::SendToClientResponse* response) {
    auto s = tcp_.find_conn(request->conn_id());
    if (!s) {
        response->set_code(1);  // 连接不存在
        return grpc::Status::OK;
    }
    s->send_packet(static_cast<uint16_t>(request->msg_type()), request->seq(), request->body());
    response->set_code(0);
    return grpc::Status::OK;
}

}  // namespace gateway
