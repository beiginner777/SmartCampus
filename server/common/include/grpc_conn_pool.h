#pragma once

#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>

namespace common {

// gRPC 客户端连接池：复用 channel/stub，避免每次调用都 CreateChannel（TCP 握手开销）。
// StubT 由使用方提供（如 gatewayrpc::GatewayControl::Stub），通过工厂函数创建 stub。
// 说明：gRPC channel 本身线程安全 + 多路复用，这里复用的是「按 peer 缓存 channel」，而非开一堆连接。
template <typename StubT>
class GrpcConnPool {
public:
    using StubFactory = std::function<std::unique_ptr<StubT>()>;

    GrpcConnPool(size_t pool_size, StubFactory factory) {
        for (size_t i = 0; i < pool_size; ++i) {
            stubs_.push(factory());
        }
    }

    // 借一个 stub（池空则阻塞等待归还）
    std::unique_ptr<StubT> acquire() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return !stubs_.empty(); });
        auto stub = std::move(stubs_.front());
        stubs_.pop();
        return stub;
    }

    // 还一个 stub
    void release(std::unique_ptr<StubT> stub) {
        if (!stub) {
            return;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        stubs_.push(std::move(stub));
        cv_.notify_one();
    }

private:
    std::queue<std::unique_ptr<StubT>> stubs_;
    std::mutex mutex_;
    std::condition_variable cv_;
};

}  // namespace common
