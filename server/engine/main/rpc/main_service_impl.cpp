//
// Created by guoru on 2026/12/31.
//

#include "main_service_impl.h"

namespace mainnode {

grpc::Status MainServiceImpl::ForwardMessage(grpc::ServerContext*,
                            const smartcampus::internal::ForwardMessageRequest* req,
                            smartcampus::internal::ForwardMessageResponse* resp) {
    engine_->dispatch(req->conn_id(), req->uid(), req->seq(),
                      req->msg_type(), req->body());
    resp->set_code(0);
    return grpc::Status::OK;
}

grpc::Status MainServiceImpl::HandleHttp(grpc::ServerContext*,
                        const smartcampus::internal::HttpRequest* req,
                        smartcampus::internal::HttpResponse* resp) {
    int code = 0;
    std::string body;
    std::map<std::string, std::string> params;
    for (const auto& kv : req->params()) {
        params[kv.first] = kv.second;
    }
    engine_->handle_http(req->path(), params, &code, &body);
    resp->set_code(code);
    resp->set_body(body);
    return grpc::Status::OK;
}

} // namespace