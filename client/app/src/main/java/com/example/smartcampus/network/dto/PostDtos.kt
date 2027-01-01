package com.example.smartcampus.network.dto

import kotlinx.serialization.SerialName
import kotlinx.serialization.Serializable

/**
 * M4 广播（状态气泡 / 找搭子 / 带饭）相关 DTO，与服务端对齐。
 *
 * - client_bc_id 客户端生成的唯一广播标识（用于确认某条广播是否发送成功）
 * - bc_id        服务端生成的递增广播序号（btype=0 邻近广播时为 null）
 * - btype        0=邻近广播 1=区域广播
 */

/** 发布广播请求（C→S，POST_REQ 0x0008） */
@Serializable
data class PostReportReq(
    @SerialName("client_bc_id") val clientBcId: String,
    val content: String,
    val tags: List<String> = emptyList(),
    val lng: Double,
    val lat: Double,
    @SerialName("btype") val btype: Int = 0,
)

/** 发布广播 ACK（S→C，POST_RESP 0x800B） */
@Serializable
data class PostResp(
    val code: Int = -1,
    val msg: String = "",
    @SerialName("client_bc_id") val clientBcId: String = "",
    @SerialName("bc_id") val bcId: Long? = null,
    val ts: Long = 0,
)

/** 广播推送（S→C，POST_BROADCAST 0x800C）；也是历史广播列表项格式 */
@Serializable
data class PostBroadcast(
    @SerialName("from_uid") val fromUid: Long,
    val content: String,
    val tags: List<String> = emptyList(),
    val lng: Double,
    val lat: Double,
    @SerialName("btype") val btype: Int = 0,
    @SerialName("bc_id") val bcId: Long? = null,
    val ts: Long = 0,
)

/** 拉附近广播历史请求（C→S，POST_LIST_REQ 0x0009） */
@Serializable
data class PostListReq(
    val lng: Double,
    val lat: Double,
    val limit: Int = 20,
)

/** 附近广播历史响应（S→C，POST_LIST_RESP 0x800D；list 为推送格式数组） */
@Serializable
data class PostListResp(
    val code: Int = -1,
    val list: List<PostBroadcast> = emptyList(),
)
