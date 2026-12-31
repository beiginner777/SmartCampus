#include "async_thread_pool.h"

namespace common {

AsyncThreadPool::AsyncThreadPool(std::size_t thread_count) {
    start(thread_count);
}

AsyncThreadPool::~AsyncThreadPool() {
    stop();
}

void AsyncThreadPool::start(std::size_t thread_count) {
    for (std::size_t i = 0; i < thread_count; ++i) {
        threads_.emplace_back([this] {
            while (running_.load()) {
                Task task;
                {
                    std::unique_lock<std::mutex> lock(mtx_);
                    cond_.wait(lock, [this] { return !running_.load() || !queue_.empty(); });
                    if (!running_.load()) {
                        return;
                    }
                    task = std::move(queue_.front());
                    queue_.pop();
                }
                task();
            }
        });
    }
}

void AsyncThreadPool::stop() {
    running_.store(false);
    cond_.notify_all();
    for (auto& t : threads_) {
        if (t.joinable()) {
            t.join();
        }
    }
}

}  // namespace common
