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

constexpr quint16 kMonitorSubReq = 0x0008;    // 订阅监控指标（占位，待后端对齐）
constexpr quint16 kMonitorDataResp = 0x800B;  // 监控指标推送（占位，待后端对齐）

// 配置面板（占位，待后端对齐）
constexpr quint16 kConfigSchemaReq = 0x0009;  // 请求配置 schema（动态渲染表单）
constexpr quint16 kConfigSchemaResp = 0x8009;
constexpr quint16 kConfigGetReq = 0x000A;     // 查看配置版本/阈值
constexpr quint16 kConfigUpdateReq = 0x000B;  // 管理员更新配置，触发热更新
constexpr quint16 kConfigResp = 0x800A;       // 配置结果/版本/回滚状态

}  // namespace net
