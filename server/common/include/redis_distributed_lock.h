#pragma once

#include "redis_pool.h"

#include <atomic>
#include <string>
#include <thread>

namespace common {

// Redis 分布式锁（不可重入，看门狗自动续期，RAII）。
// 加锁 / 续期 / 解锁全部走 Lua 原子（加锁 SET NX PX，续期和解锁都先校验 holder 再操作，防误删）。
// 看门狗线程周期续期（租期/3），业务执行多久锁就续多久，不依赖「预估业务时长」。
class RedisDistributedLock {
public:
    RedisDistributedLock(RedisPool& redis, const std::string& key, int lease_time_ms = 5000);
    ~RedisDistributedLock();  // 析构兜底解锁

    RedisDistributedLock(const RedisDistributedLock&) = delete;
    RedisDistributedLock& operator=(const RedisDistributedLock&) = delete;

    // 尝试加锁，最多等待 wait_timeout_ms 毫秒；成功返回 true
    bool try_lock(int wait_timeout_ms);
    // 解锁 + 停看门狗
    void unlock();

private:
    void start_watchdog();
    void stop_watchdog();
    bool renew_expire();
    static std::string generate_holder_id();

    RedisPool& redis_;
    std::string key_;
    std::string holder_id_;
    int lease_time_ms_;
    bool locked_{false};
    std::atomic_bool released_{false};
    std::thread watchdog_;
};

}  // namespace common
