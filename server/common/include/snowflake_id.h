#pragma once

#include <chrono>
#include <cstdint>

namespace common {

// 单节点简化雪花 ID：1 符号位 | 41 时间戳 | 10 机器号 | 12 序列号
//   - 时间戳：从自定义 epoch（2024-01-01）起算的毫秒数，约 69 年不溢出；
//   - 机器号：单节点固定 0（未来多节点时改成实际值即可，位布局不变）；
//   - 序列号：同一毫秒内自增 0~4095，用尽等下一毫秒；
//   - 时钟回拨：沿用 last_ts_ + 序列自增兜底，保证 id 单调递增不重复。
// 用于 chatmessage 的 message_id（main 落库前生成，满足「先 ACK 后落库」+「有序游标拉取」）。
class SnowflakeId {
public:
    SnowflakeId() = default;

    uint64_t next() {
        uint64_t ts = now_ms();
        if (ts < last_ts_) {
            ts = last_ts_;  // 时钟回拨：沿用 last_ts_
        }
        if (ts == last_ts_) {
            seq_ = (seq_ + 1) & kSeqMask;
            if (seq_ == 0) {
                ts = wait_next_ms(last_ts_);  // 该毫秒 4096 个用尽，等下一毫秒
            }
        } else {
            seq_ = 0;
        }
        last_ts_ = ts;
        return (ts << kTsShift) | (kMachineId << kSeqBits) | seq_;
    }

private:
    static constexpr uint64_t kEpoch = 1704067200000ULL;  // 2024-01-01 00:00:00 UTC（毫秒）
    static constexpr int kSeqBits = 12;                    // 序列号 12 位
    static constexpr int kMachineBits = 10;                // 机器号 10 位（单节点固定 0）
    static constexpr int kTsShift = kSeqBits + kMachineBits;
    static constexpr uint64_t kSeqMask = (1ULL << kSeqBits) - 1;
    static constexpr uint64_t kMachineId = 0;              // 单节点机器号

    uint64_t now_ms() const {
        auto now = std::chrono::system_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
        return static_cast<uint64_t>(ms) - kEpoch;
    }

    uint64_t wait_next_ms(uint64_t last) {
        uint64_t ts = now_ms();
        while (ts <= last) {
            ts = now_ms();
        }
        return ts;
    }

    uint64_t last_ts_ = 0;
    uint64_t seq_ = 0;
};

}  // namespace common
