//
// Created by guoru on 2026/12/31.
//

#include "internal_service_impl.h"

namespace mainnode {

grpc::Status InternalServiceImpl::Call(grpc::ServerContext*,
                  const smartcampus::internal::RpcRequest* req,
                  smartcampus::internal::RpcResponse* resp) {
    std::string result = engine_->rpc_call(req->method(), req->request_id(), req->payload());
    resp->set_request_id(req->request_id());
    resp->set_payload(result);
    return grpc::Status::OK;
}

} // namespace