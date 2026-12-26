#include "main_client.h"

#include "logger.h"

#include <grpcpp/grpcpp.h>

#include <utility>

namespace gateway {

MainClient::MainClient(std::string main_addr) {
    auto channel = grpc::CreateChannel(std::move(main_addr), grpc::InsecureChannelCredentials());
    stub_ = smartcampus::internal::MainService::NewStub(channel);
}

void MainClient::forward(const std::string& conn_id, uint32_t uid, uint32_t seq,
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
        LOG_WARN("转发 main 失败: {}", st.error_message());
    }
}

void MainClient::handle_http(const std::string& path,
                             const std::map<std::string, std::string>& params,
                             int* code, std::string* body) {
    std::string json = "";
    for (auto& [k,v] : params) {
        json += (k + ":" + v + " ");
    }
    LOG_INFO("转发HTTP消息给main节点：path={}, body={}",path, json);
    smartcampus::internal::HttpRequest req;
    req.set_path(path);
    for (const auto& kv : params) {
        (*req.mutable_params())[kv.first] = kv.second;
    }

    smartcampus::internal::HttpResponse resp;
    grpc::ClientContext ctx;
    grpc::Status st = stub_->HandleHttp(&ctx, req, &resp);
    if (!st.ok()) {
        LOG_WARN("handle_http 失败: {}", st.error_message());
        *code = 5;
        *body = "{\"msg\":\"main 不可达\"}";
        return;
    }
    *code = resp.code();
    *body = resp.body();
}

}  // namespace gateway
