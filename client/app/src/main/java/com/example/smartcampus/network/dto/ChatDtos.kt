package com.example.smartcampus.network.dto

import kotlinx.serialization.SerialName
import kotlinx.serialization.Serializable

/**
 * M4 单聊相关 JSON DTO，与服务端对齐。
 *
 * 字段约定（与服务端 Lua 侧 jsoncpp 对齐，多字字段用下划线）：
 *  - thread_id     会话 id（客户端发 0 表示新建会话，服务端创建后通过 ACK 回真实 thread_id）
 *  - client_msg_id 客户端生成的唯一消息标识（幂等去重）
 *  - msg_id        服务端生成的唯一序号（递增，区分消息顺序）
 *  - msg_type      消息类型：0 文本 1 图片 2 表情
 */

/** 单聊消息（历史列表 / 本地展示通用） */
@Serializable
data class ChatMessage(
    @SerialName("msg_id") val msgId: String = "",
    @SerialName("from_uid") val fromUid: Long,
    @SerialName("to_uid") val toUid: Long,
    @SerialName("thread_id") val threadId: Long,
    val content: String,
    @SerialName("client_msg_id") val clientMsgId: String = "",
    val status: Int = 0,
    @SerialName("msg_type") val msgType: Int = 0,
    val ts: Long = 0,
)

/** 发送单聊请求（C→S，CHAT_SEND_REQ 0x000A；thread_id=0 表示新建会话） */
@Serializable
data class ChatSendReq(
    @SerialName("to_uid") val toUid: Long,
    @SerialName("thread_id") val threadId: Long,
    @SerialName("client_msg_id") val clientMsgId: String,
    val content: String,
    @SerialName("msg_type") val msgType: Int = 0,
)

/** 发送单聊 ACK（S→C，CHAT_SEND_RESP 0x800E） */
@Serializable
data class ChatSendResp(
    val code: Int = -1,
    val msg: String = "",
    @SerialName("thread_id") val threadId: Long = 0,
    @SerialName("client_msg_id") val clientMsgId: String = "",
    @SerialName("msg_id") val msgId: String = "",
    val ts: Long = 0,
)

/** 收到单聊消息推送（S→C，CHAT_RECV 0x800F） */
@Serializable
data class ChatRecv(
    @SerialName("from_uid") val fromUid: Long,
    @SerialName("thread_id") val threadId: Long = 0,
    val content: String,
    @SerialName("msg_id") val msgId: String = "",
    @SerialName("msg_type") val msgType: Int = 0,
    @SerialName("ts") val ts: Long = 0
)

/** 拉单聊历史请求（C→S，CHAT_HISTORY_REQ 0x000B） */
@Serializable
data class ChatHistoryReq(
    @SerialName("to_uid") val toUid: Long,
    val limit: Int = 50,
)

/** 单聊历史响应（S→C，CHAT_HISTORY_RESP 0x8010） */
@Serializable
data class ChatHistoryResp(
    val code: Int = -1,
    @SerialName("to_uid") val toUid: Long,
    @SerialName("thread_id") val threadId: Long = 0,
    val list: List<ChatMessage> = emptyList(),
)
