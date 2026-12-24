#pragma once

#include <algorithm>

// 指数退避计算器：1s → 2s → 4s → … → 30s 封顶
// TODO:到达30s之后如何如何？
class Backoff {
public:
    int nextDelayMs() {
        const int d = currentMs_;
        currentMs_ = std::min(currentMs_ * 2, kMaxMs_);
        return d;
    }

    void reset() { currentMs_ = kInitialMs_; }

private:
    static constexpr int kInitialMs_ = 1000;
    static constexpr int kMaxMs_ = 30000;
    int currentMs_ = kInitialMs_;
};
