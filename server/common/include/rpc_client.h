#pragma once

#include "async_thread_pool.h"
#include "internal_msg.grpc.pb.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace common {

// 服务间 RPC 客户端：维护各节点的 NodeService Stub，异步发送请求。
//   - add_node 建各节点的 gRPC Stub（节点路由由 node.lua 驱动，引擎启动时逐个注册）；
//   - call_without_waiting 把「gRPC 同步调用 + 回包回调」commit 进线程池，
//     阻塞发生在线程池线程，不阻塞业务线程（dispatch 所在线程）；
//   - 回包通过 on_response（request_id + payload）回调，由引擎持锁处理。
class RpcClient {
public:
    using ResponseHandler = std::function<void(uint32_t request_id, const std::string& payload)>;

    RpcClient(ResponseHandler on_response, std::size_t thread_count);

    // 注册节点（节点名 → host:port），建立 NodeService Stub
    void add_node(const std::string& name, const std::string& host, uint16_t port);

    // 生成自增请求 ID
    uint32_t next_request_id();

    // 异步发送（fire-and-forget + 回包回调）
    void call_without_waiting(const std::string& target, const std::string& method,
                              uint32_t request_id, const std::string& payload);

private:
    std::unordered_map<std::string, std::unique_ptr<smartcampus::internal::NodeService::Stub>> stubs_;
    ResponseHandler on_response_;
    // pool_ 声明在最后：析构时最先 stop（join 所有在途任务），保证 stubs_/on_response_ 释放前任务已执行完
    AsyncThreadPool pool_;
    std::atomic<uint32_t> next_id_{0};
};

}  // namespace common
