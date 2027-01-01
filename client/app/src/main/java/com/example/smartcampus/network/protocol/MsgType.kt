package com.example.smartcampus.network.protocol

/**
 * 消息类型字段表，与服务端 `common/include/protocol.h` 的 `MsgType` **严格对齐**。
 *
 * - 0x0001/0x0002（原 register/login）已迁移到 HTTP AuthServer，保留不用；
 * - 响应消息最高位（0x8000）为 1，见 [isResponse]。
 */
object MsgType {

    // —— 请求 / 通知（客户端 → 服务端）——
    const val HEARTBEAT_REQ = 0x0003  // 心跳
    const val LOGOUT_REQ = 0x0004     // 登出
    const val AUTH_REQ = 0x0006       // 首包鉴权：携带 JWT token
    const val POSITION_REPORT_REQ = 0x0007  // 坐标上报
    const val CHAT_SEND_REQ = 0x0020        // 聊天文本消息发送
    const val CHAT_HISTORY_REQ = 0x0022     // 拉聊天消息历史/离线
    const val POST_REQ = 0x0023             // 发布气泡（找搭子/带饭）
    const val POST_LIST_REQ = 0x0027        // 拉附近气泡历史（broadcast 页，预留）

    // —— 响应 / 推送（服务端 → 客户端）——
    const val HEARTBEAT_RESP = 0x8003
    const val LOGOUT_RESP = 0x8004
    const val KICK_NOTIFY = 0x8005    // 服务端推送：已在别处登录 / 心跳超时
    const val AUTH_RESP = 0x8006
    const val POSITION_REPORT_RESP = 0x8007  // 坐标上报响应（带 nearby）
    const val USER_ENTER = 0x8008            // 推送：附近用户进入
    const val USER_LEAVE = 0x8009            // 推送：附近用户离开
    const val POSITION_UPDATE = 0x800A       // 推送：附近用户坐标更新
    const val CHAT_SEND_RESP = 0x8020        // 聊天文本消息发送 ACK
    const val CHAT_RECV = 0x8021             // 推送：收到聊天消息
    const val CHAT_HISTORY_RESP = 0x8022     // 聊天消息历史响应
    const val POST_RESP = 0x8023             // 发布气泡响应（ACK）
    const val POST_BROADCAST = 0x8024        // 推送：附近用户发布的气泡
    const val POST_LIST_RESP = 0x8027        // 附近气泡历史响应

    const val ERROR = 0x8000          // 通用错误

    /** 0x8000 位为响应标志 */
    fun isResponse(msgType: Int): Boolean = (msgType and 0x8000) != 0
}
