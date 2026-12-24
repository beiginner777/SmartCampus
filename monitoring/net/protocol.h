#pragma once

#include <QtGlobal>

// 网关 TCP 协议消息类型（对齐 server/common/include/protocol.h，大端）。
namespace net {

constexpr quint16 kAuthReq = 0x0006;        // 首包鉴权：携带 JWT token
constexpr quint16 kHeartbeatReq = 0x0003;   // 心跳
constexpr quint16 kLogoutReq = 0x0004;      // 登出

constexpr quint16 kAuthResp = 0x8006;
constexpr quint16 kHeartbeatResp = 0x8003;
constexpr quint16 kLogoutResp = 0x8004;
constexpr quint16 kKickNotify = 0x8005;     // 服务端推送：已在别处登录/心跳超时
constexpr quint16 kError = 0x8000;

}  // namespace net
