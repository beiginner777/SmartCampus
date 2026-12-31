#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace common {

// 异步线程池：commit 一个任务到队列，由 worker 线程执行。
// 用于 RPC 的异步发送——每个任务阻塞等 gRPC 回包，回包到达后调引擎回调，
// 避免阻塞业务线程（dispatch 所在线程）。
// 由 JerryAsyncThreadPool 改造而来：去掉单例，改为显式构造实例（每个节点独立持有，线程数可配）。
class AsyncThreadPool {
public:
    using Task = std::function<void()>;

    explicit AsyncThreadPool(std::size_t thread_count);
    ~AsyncThreadPool();

    AsyncThreadPool(const AsyncThreadPool&) = delete;
    AsyncThreadPool& operator=(const AsyncThreadPool&) = delete;

    // 提交任务，返回 future。
    // future 可以丢弃：shared state 由 packaged_task 的 shared_ptr（被队列里的 lambda 捕获）保证，
    // 不会因 future 析构而悬空。
    template <typename F, typename... Args>
    auto commit(F&& f, Args&&... args) -> std::future<decltype(f(args...))> {
        using RetType = decltype(f(args...));

        if (!running_.load()) {
            return std::future<RetType>();
        }

        auto task = std::make_shared<std::packaged_task<RetType()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...));
        std::future<RetType> future = task->get_future();

        {
            std::lock_guard<std::mutex> lock(mtx_);
            queue_.push([task] { (*task)(); });
        }
        cond_.notify_one();
        return future;
    }

private:
    void start(std::size_t thread_count);
    void stop();

    std::atomic_bool running_{true};
    std::mutex mtx_;
    std::condition_variable cond_;
    std::vector<std::thread> threads_;
    std::queue<Task> queue_;
};

}  // namespace common
