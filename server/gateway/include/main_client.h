#pragma once

#include "internal_msg.grpc.pb.h"

#include <map>
#include <memory>
#include <string>

namespace gateway {

// gate 调 main 的 gRPC 客户端：转发业务消息 + HTTP 登录/注册（MainService）
class MainClient {
public:
    explicit MainClient(std::string main_addr);

    void forward(const std::string& conn_id, uint32_t uid, uint32_t seq,
                 uint32_t msg_type, const std::string& body);

    // HTTP 登录/注册（同步）：调 main 的 HandleHttp，返回 code, body
    void handle_http(const std::string& path,
                     const std::map<std::string, std::string>& params,
                     int* code, std::string* body);

private:
    std::unique_ptr<smartcampus::internal::MainService::Stub> stub_;
};

}  // namespace gateway
