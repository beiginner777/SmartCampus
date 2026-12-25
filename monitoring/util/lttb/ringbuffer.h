#pragma once

#include <mutex>
#include <vector>

// 环形缓冲：定长 + 头指针，满后 push 覆盖最旧。线程安全（采集线程写、UI 线程读）。
template <typename T>
class RingBuffer {
public:
    explicit RingBuffer(int capacity) : buf_(capacity > 0 ? capacity : 1) {}

    void push(const T& v) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (size_ < int(buf_.size())) {
            buf_[(head_ + size_) % int(buf_.size())] = v;
            ++size_;
        } else {
            buf_[head_] = v;  // 满，覆盖最旧
            head_ = (head_ + 1) % int(buf_.size());
        }
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        head_ = 0;
        size_ = 0;
    }

    int size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return size_;
    }

    int capacity() const { return int(buf_.size()); }

    // 第 i 个元素（0 = 最旧）
    T at(int i) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return buf_[(head_ + i) % int(buf_.size())];
    }

    std::vector<T> toVector() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<T> out;
        out.reserve(size_);
        for (int i = 0; i < size_; ++i) {
            out.push_back(buf_[(head_ + i) % int(buf_.size())]);
        }
        return out;
    }

private:
    std::vector<T> buf_;
    int head_ = 0;  // 最旧元素索引
    int size_ = 0;
    mutable std::mutex mutex_;
};
