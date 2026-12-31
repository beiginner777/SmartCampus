//
// Created by guoru on 2026/12/31.
//

#ifndef SMART_CAMPUS_SERVER_MAIN_SERVICE_IMPL_H
#define SMART_CAMPUS_SERVER_MAIN_SERVICE_IMPL_H

#include "../engine.h"

namespace mainnode {

// MainService 服务实现：接收 gate 转发，转调 Engine::dispatch / handle_http
class MainServiceImpl final : public smartcampus::internal::MainService::Service {
public:
    explicit MainServiceImpl(Engine* engine) : engine_(engine) {}

    grpc::Status ForwardMessage(grpc::ServerContext*,
                                const smartcampus::internal::ForwardMessageRequest* req,
                                smartcampus::internal::ForwardMessageResponse* resp) override;

    grpc::Status HandleHttp(grpc::ServerContext*,
                            const smartcampus::internal::HttpRequest* req,
                            smartcampus::internal::HttpResponse* resp) override;

private:
    Engine* engine_;
};

}

#endif //SMART_CAMPUS_SERVER_MAIN_SERVICE_IMPL_H
