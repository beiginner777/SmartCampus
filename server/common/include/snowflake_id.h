#pragma once

#include <cassert>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <thread>

namespace common {

// 单节点简化雪花 ID：1 符号位 | 41 时间戳 | 10 机器号 | 12 序列号
//   - 时间戳：从自定义 epoch（2024-01-01）起算的毫秒数，约 69 年不溢出；
//   - 机器号：单节点固定 0（未来多节点时改成实际值即可，位布局不变）；
//   - 序列号：同一毫秒内自增 0~4095，用尽等下一毫秒；
//   - 时钟回拨：小回拨沿用 last_ts_ + 序列自增兜底，保证 id 单调递增不重复。大回拨抛出异常/换为逻辑时钟
// 用于 chatmessage 的 message_id（main 落库前生成，满足「先 ACK 后落库」+「有序游标拉取」）。
class SnowflakeId {
public:
    explicit SnowflakeId(uint64_t machine_id = 0) : machine_id_(machine_id) {
        if (machine_id_ > kMachineMask) {
            throw std::invalid_argument("machine_id out of 10-bit range");
        }
    }

    SnowflakeId(const SnowflakeId&) = delete;
    SnowflakeId& operator=(const SnowflakeId&) = delete;

    uint64_t next() {
        uint64_t ts = now_ms();

        if (ts < last_ts_) {
            // 时钟回拨：沿用 last_ts_，保证单调
            ts = last_ts_;
        }

        if (ts == last_ts_) {
            seq_ = (seq_ + 1) & kSeqMask;
            if (seq_ == 0) {
                ts = wait_next_ms(last_ts_);
            }
        } else {
            seq_ = 0;
        }

        // 关键：强制保证 ts 不超过 41 位，否则会冲进符号位
        if (ts > kTsMask) {
            throw std::overflow_error("snowflake timestamp exceeds 41 bits");
        }

        last_ts_ = ts;

        uint64_t id = (ts << kTsShift)
                    | (machine_id_ << kSeqBits)
                    | seq_;

        // bit 63 必须为 0
        assert((id >> 63) == 0);
        return id;
    }

private:
    static constexpr uint64_t kEpoch = 1704067200000ULL; // 2024-01-01 UTC ms
    static constexpr int kSeqBits = 12;
    static constexpr int kMachineBits = 10;
    static constexpr int kTsBits = 41;
    static constexpr int kTsShift = kSeqBits + kMachineBits; // 22

    static constexpr uint64_t kSeqMask = (1ULL << kSeqBits) - 1;         // 12 位
    static constexpr uint64_t kMachineMask = (1ULL << kMachineBits) - 1; // 10 位
    static constexpr uint64_t kTsMask = (1ULL << kTsBits) - 1;           // 41 位

    // 1 符号位 + 41 + 10 + 12 = 64；有效数据 63 位，符号位恒 0
    static_assert(kTsBits + kMachineBits + kSeqBits == 63,
                  "layout must leave sign bit empty");

    uint64_t now_ms() const {
        auto now = std::chrono::system_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      now.time_since_epoch()).count();

        if (ms < static_cast<long long>(kEpoch)) {
            throw std::runtime_error("system clock is before snowflake epoch");
        }
        return static_cast<uint64_t>(ms) - kEpoch;
    }

    uint64_t wait_next_ms(uint64_t last) {
        uint64_t ts;
        do {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            ts = now_ms();
        } while (ts <= last);
        return ts;
    }

    uint64_t machine_id_ = 0;
    uint64_t last_ts_ = 0;
    uint64_t seq_ = 0;
};

} // namespace common
