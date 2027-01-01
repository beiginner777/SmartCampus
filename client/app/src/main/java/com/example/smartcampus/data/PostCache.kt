package com.example.smartcampus.data

import com.example.smartcampus.network.dto.PostReportReq

/**
 * 广播发送缓存：client_bc_id → 发送内容。
 *
 * 发送时由发送方写入，ACK 回来后由广播页取出重建「自己发的」消息用于展示。
 * 仅主线程访问（ViewModel scope），无需加锁。
 */
class PostCache {

    private val pending = mutableMapOf<String, PostReportReq>()

    fun put(clientBcId: String, req: PostReportReq) {
        pending[clientBcId] = req
    }

    fun remove(clientBcId: String): PostReportReq? = pending.remove(clientBcId)
}
