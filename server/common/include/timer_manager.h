#pragma once

#include <chrono>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace common {

// 定时器队列（非时间轮）：每个引擎一个，供 Lua timer binder 使用。
// 线程安全：call_once/call_multi/remove（Lua 线程）与 tick（定时线程）并发访问，内部加锁。
// 定时粒度由引擎的定时线程决定（100ms tick），本类只负责「何时到期」的判定与推进。
class TimerManager {
public:
    // 一次性定时器：interval 秒后到期一次，tick 取出后自动移除。
    void call_once(uint64_t id, double interval) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto& t = timers_[id];
        t.id = id;
        t.interval = interval;
        t.is_multi = false;
        t.next_due = now_ms() + ms_of(interval);
    }

    // 周期定时器：每 interval 秒到期一次，直到 remove。
    void call_multi(uint64_t id, double interval) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto& t = timers_[id];
        t.id = id;
        t.interval = interval;
        t.is_multi = true;
        t.next_due = now_ms() + ms_of(interval);
    }

    void remove(uint64_t id) {
        std::lock_guard<std::mutex> lock(mtx_);
        timers_.erase(id);
    }

    // 取出所有到期定时器并推进（周期定时器顺延到下个周期），返回 {id, is_multi}。
    std::vector<std::pair<uint64_t, bool>> tick() {
        std::lock_guard<std::mutex> lock(mtx_);
        uint64_t now = now_ms();
        std::vector<std::pair<uint64_t, bool>> due;
        for (auto it = timers_.begin(); it != timers_.end();) {
            auto& t = it->second;
            if (now < t.next_due) {
                ++it;
                continue;
            }
            due.push_back({t.id, t.is_multi});
            if (t.is_multi) {
                // 周期定时器：顺延；若落后多个周期，跳到最近的未来点（不补跑）。
                uint64_t step = ms_of(t.interval);
                if (step == 0) step = 1;
                t.next_due += step;
                if (t.next_due <= now) t.next_due = now + step;
                ++it;
            } else {
                it = timers_.erase(it);  // 一次性：取出即移除
            }
        }
        return due;
    }

private:
    struct Timer {
        uint64_t id = 0;
        double interval = 0;   // 秒
        uint64_t next_due = 0; // 单调毫秒
        bool is_multi = false;
    };

    static uint64_t now_ms() {
        return static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch())
                .count());
    }

    static uint64_t ms_of(double sec) {
        return static_cast<uint64_t>(sec * 1000.0);
    }

    std::mutex mtx_;
    std::unordered_map<uint64_t, Timer> timers_;
};

}  // namespace common
