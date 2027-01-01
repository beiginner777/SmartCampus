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
enum class MsgType : uint16_t {
    // ----------------- 请求 / 内部通知 -------------------
    // Auth
    kHeartbeatReq = 0x0003,  // 心跳
    kLogoutReq = 0x0004,     // 登出
    kAuthReq = 0x0006,       // 首包鉴权：携带 JWT token
    // Pos
    kPositionReportReq = 0x0007,  // 坐标上报：{"lng","lat"}
    // 内部消息类型
    kUserOffline = 0x0010,        // 内部：gate 通知 agent 用户下线（断开/登出）
    // 即时通讯（单聊与群聊请求与响应的msg-type一致，使用 session_type 区分即可）
    kChatSendReq = 0x0020,     // 发消息：{"to_uid","content","client_msg_id","message_type"}
    kChatHistoryReq = 0x0022,  // 拉历史：{"to_uid","before_message_id","limit"}
    // 附近广播（不落库，纯实时；btype=1 区域广播预留）
    kBroadcastReq = 0x0023,    // 发广播：{"client_bc_id","content","tags","lng","lat","btype"}
    // 拉取区域通知的广播消息
    kBroadcastHistoryReq = 0x0027, // 预留

    // ----------------- 回包 / 推送 -------------------
    kHeartbeatResp = 0x8003,
    kLogoutResp = 0x8004,
    kKickNotify = 0x8005,    // 服务端推送：已在别处登录/心跳超时
    kAuthResp = 0x8006,
    kPositionReportResp = 0x8007,  // {"code","nearby":[{"uid","lng","lat","nickname"}]}
    kUserEnter = 0x8008,     // 推送：{"uid","lng","lat","nickname"}
    kUserLeave = 0x8009,     // 推送：{"uid"}
    kPositionUpdate = 0x800A,// 推送：{"uid","lng","lat"}
    kChatSendResp = 0x8020,     // {"code","msg_id"}
    kChatMessagePush = 0x8021,  // 推送：{"from_uid","content","msg_id","message_type","created_at"}
    kChatHistoryResp = 0x8022,  // {"code","messages":[...]}
    kBroadcastResp = 0x8023,    // {"code","msg","client_bc_id","ts"}：0=成功 1=参数错误 2=含敏感词 3=区域广播未实现
    kBroadcastPush = 0x8024,    // 推送：{"from_uid","content","tags","lng","lat","btype","ts"}
    kBroadcastHistoryResp = 0x8027, // 预留

    kError = 0x8000, // 通用错误响应
};

constexpr bool is_response(uint16_t msg_type) { return (msg_type & 0x8000u) != 0; }

}  // namespace common
