//
// Created by guoru on 2026/12/31.
//

#ifndef SMART_CAMPUS_SERVER_INTERNAL_SERVICE_IMPL_H
#define SMART_CAMPUS_SERVER_INTERNAL_SERVICE_IMPL_H

#include "../engine.h"

namespace workernode {

// NodeService 服务实现：服务间 RPC，收到请求转调 Engine::rpc_call
class InternalServiceImpl final : public smartcampus::internal::NodeService::Service {
public:
    explicit InternalServiceImpl(Engine* engine) : engine_(engine) {}

    grpc::Status Call(grpc::ServerContext*,
                      const smartcampus::internal::RpcRequest* req,
                      smartcampus::internal::RpcResponse* resp) override;

private:
    Engine* engine_;
};

}


#endif //SMART_CAMPUS_SERVER_INTERNAL_SERVICE_IMPL_H
