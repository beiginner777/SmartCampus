#pragma once

#include <cstdint>

namespace common {

// 自定义二进制协议头
// M0 阶段仅定义结构体占位; M1 实现 Codec 编解码 + 粘包/拆包处理
// 协议格式: 长度前缀(4) + 消息类型(2) + 序列号(4) + body(变长)
// 相比 JSON, 二进制协议显著压缩单条消息体积 (见设计方案)
#pragma pack(push, 1)
struct PacketHeader {
    uint32_t length;    // 数据体长度 (不含头部, 网络字节序)
    uint16_t msg_type;  // 消息类型
    uint32_t seq;       // 序列号, 用于请求/响应匹配与去重
};
#pragma pack(pop)

constexpr uint32_t kHeaderSize = sizeof(PacketHeader);  // 10 字节
constexpr uint32_t kMaxPacketSize = 1024 * 1024;        // 单包上限 1MB

// 消息类型：低 15 位为请求/通知编号，0x8000 位表示响应
// 0x0001/0x0002 原为 register/login，已迁移到 HTTP AuthServer（编号保留不用）
enum class MsgType : uint16_t {
    kAuthReq = 0x0006,       // 首包鉴权：携带 JWT token
    kHeartbeatReq = 0x0003,  // 心跳
    kLogoutReq = 0x0004,     // 登出
    kPositionReportReq = 0x0007,  // 坐标上报：{"lng","lat"}
    kUserOffline = 0x0010,        // 内部：gate 通知 agent 用户下线（断开/登出）

    // 即时通讯（单聊；0x0021 群聊发送预留）
    kChatSendReq = 0x0020,     // 发消息：{"to_uid","content","client_msg_id","message_type"}
    kChatHistoryReq = 0x0022,  // 拉历史：{"to_uid","before_message_id","limit"}

    kAuthResp = 0x8006,
    kHeartbeatResp = 0x8003,
    kLogoutResp = 0x8004,
    kKickNotify = 0x8005,    // 服务端推送：已在别处登录/心跳超时
    kPositionReportResp = 0x8007,  // {"code","nearby":[{"uid","lng","lat","nickname"}]}
    kUserEnter = 0x8008,     // 推送：{"uid","lng","lat","nickname"}
    kUserLeave = 0x8009,     // 推送：{"uid"}
    kPositionUpdate = 0x800A,// 推送：{"uid","lng","lat"}
    kChatSendResp = 0x8020,     // {"code","message_id"}
    kChatMessagePush = 0x8021,  // 推送：{"from_uid","content","message_id","message_type","created_at"}
    kChatHistoryResp = 0x8023,  // {"code","messages":[...]}
    kError = 0x8000,
};

constexpr bool is_response(uint16_t msg_type) { return (msg_type & 0x8000u) != 0; }

}  // namespace common
