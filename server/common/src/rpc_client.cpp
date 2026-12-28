#include "rpc_client.h"

#include <grpcpp/grpcpp.h>

#include <utility>

namespace common {

RpcClient::RpcClient(ResponseHandler on_response, std::size_t thread_count)
    : on_response_(std::move(on_response)), pool_(thread_count) {}

void RpcClient::add_node(const std::string& name, const std::string& host, uint16_t port) {
    std::string addr = host + ":" + std::to_string(port);
    auto channel = grpc::CreateChannel(addr, grpc::InsecureChannelCredentials());
    stubs_[name] = smartcampus::internal::NodeService::NewStub(channel);
}

uint32_t RpcClient::next_request_id() {
    return next_id_.fetch_add(1);
}

void RpcClient::call_without_waiting(const std::string& target, const std::string& method,
                                     uint32_t request_id, const std::string& payload) {
    auto it = stubs_.find(target);
    if (it == stubs_.end()) {
        return;  // 目标节点未注册，丢弃
    }
    smartcampus::internal::NodeService::Stub* stub = it->second.get();
    pool_.commit([this, stub, method, request_id, payload] {
        smartcampus::internal::RpcRequest req;
        req.set_method(method);
        req.set_request_id(request_id);
        req.set_payload(payload);

        smartcampus::internal::RpcResponse resp;
        grpc::ClientContext ctx;
        grpc::Status st = stub->Call(&ctx, req, &resp);
        if (st.ok()) {
            on_response_(resp.request_id(), resp.payload());
        }
    });
}

}  // namespace common
