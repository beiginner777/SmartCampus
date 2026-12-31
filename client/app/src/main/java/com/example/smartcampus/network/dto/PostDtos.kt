package com.example.smartcampus.network.dto

import kotlinx.serialization.SerialName
import kotlinx.serialization.Serializable

/**
 * M4 状态气泡（找搭子 / 带饭）相关 JSON DTO，与服务端对齐。
 *
 * JSON 字段约定（与服务端 Lua 侧 jsoncpp 对齐）：
 *  - 多字字段用下划线（`msg_id`，沿用 dump.sql 的 `client_msg_id` 风格）；
 *  - 其余单字字段用 camelCase / 简写（`lng`/`lat`/`content`/`tags`/`uid`/`nickname`/`ts`）。
 */

/** 发布气泡请求（C→S，POST_REQ 0x0008） */
@Serializable
data class PostReportReq(
    val content: String,
    val tags: List<String> = emptyList(),
    val lng: Double,
    val lat: Double,
)

/** 发布气泡响应（S→C，POST_RESP 0x800B） */
@Serializable
data class PostResp(
    val code: Int = -1,
    @SerialName("msg_id") val msgId: String = "",
)

/** 气泡广播推送（S→C，POST_BROADCAST 0x800C） */
@Serializable
data class PostBroadcast(
    @SerialName("msg_id") val msgId: String = "",
    val uid: Long,
    val nickname: String = "",
    val content: String,
    val tags: List<String> = emptyList(),
    val lng: Double,
    val lat: Double,
    val ts: Long = 0,
)

/** 拉附近气泡历史请求（C→S，POST_LIST_REQ 0x0009） */
@Serializable
data class PostListReq(
    val lng: Double,
    val lat: Double,
    val limit: Int = 20,
)

/** 附近气泡历史响应（S→C，POST_LIST_RESP 0x800D） */
@Serializable
data class PostListResp(
    val code: Int = -1,
    val list: List<PostBroadcast> = emptyList(),
)
