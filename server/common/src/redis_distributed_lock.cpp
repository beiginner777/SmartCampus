#include "redis_distributed_lock.h"

#include <chrono>
#include <random>

namespace common {

namespace {

// 加锁 Lua：SET NX PX，原子；锁不存在才成功
const char* kLockLua =
    "if redis.call('set', KEYS[1], ARGV[1], 'NX', 'PX', ARGV[2]) then "
    "    return 1 "
    "else "
    "    return 0 "
    "end";

// 续期 Lua：仅当锁仍是自己持有才续期（防误续别人的锁）
const char* kRenewLua =
    "if redis.call('get', KEYS[1]) == ARGV[1] then "
    "    return redis.call('pexpire', KEYS[1], ARGV[2]) "
    "else "
    "    return 0 "
    "end";

// 解锁 Lua：仅当锁是自己持有才删（防误删别人的锁）
const char* kUnlockLua =
    "if redis.call('get', KEYS[1]) == ARGV[1] then "
    "    return redis.call('del', KEYS[1]) "
    "else "
    "    return 0 "
    "end";

}  // namespace

RedisDistributedLock::RedisDistributedLock(RedisPool& redis, const std::string& key,
                                           int lease_time_ms)
    : redis_(redis), key_(key), lease_time_ms_(lease_time_ms) {}

RedisDistributedLock::~RedisDistributedLock() {
    if (locked_) {
        unlock();
    }
}

std::string RedisDistributedLock::generate_holder_id() {
    std::random_device rd;
    return std::to_string(rd()) + "-" + std::to_string(rd());
}

bool RedisDistributedLock::try_lock(int wait_timeout_ms) {
    if (locked_) {
        return true;
    }
    holder_id_ = generate_holder_id();
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(wait_timeout_ms);
    while (true) {
        long long ret =
            redis_.eval(kLockLua, {key_}, {holder_id_, std::to_string(lease_time_ms_)});
        if (ret == 1) {
            locked_ = true;
            start_watchdog();
            return true;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void RedisDistributedLock::unlock() {
    if (!locked_) {
        return;
    }
    stop_watchdog();
    redis_.eval(kUnlockLua, {key_}, {holder_id_});
    locked_ = false;
}

bool RedisDistributedLock::renew_expire() {
    return redis_.eval(kRenewLua, {key_}, {holder_id_, std::to_string(lease_time_ms_)}) == 1;
}

void RedisDistributedLock::start_watchdog() {
    released_ = false;
    watchdog_ = std::thread([this]() {
        // 续期周期 = 租期/3，留足余量
        while (!released_.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(lease_time_ms_ / 3));
            if (released_.load()) {
                break;
            }
            renew_expire();
        }
    });
}

void RedisDistributedLock::stop_watchdog() {
    released_ = true;
    if (watchdog_.joinable()) {
        watchdog_.join();
    }
}

}  // namespace common
