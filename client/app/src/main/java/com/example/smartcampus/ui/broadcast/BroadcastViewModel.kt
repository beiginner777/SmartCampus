package com.example.smartcampus.ui.broadcast

import androidx.lifecycle.ViewModel
import androidx.lifecycle.ViewModelProvider
import androidx.lifecycle.viewModelScope
import com.example.smartcampus.data.PostCache
import com.example.smartcampus.data.UserDirectory
import com.example.smartcampus.data.UserInfo
import com.example.smartcampus.di.AppContainer
import com.example.smartcampus.location.LocationManager
import com.example.smartcampus.network.GatewayClient
import com.example.smartcampus.network.dto.PostBroadcast
import com.example.smartcampus.network.dto.PostListResp
import com.example.smartcampus.network.dto.PostResp
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch

/**
 * 广播页 ViewModel：附近广播消息流（自己发的缓存 + 实时推送 + 拉历史）。
 *
 * 「自己发的」消息内容在发送时缓存到 [PostCache]，ACK 回来后据此重建并入列表。
 */
class BroadcastViewModel(
    private val gatewayClient: GatewayClient,
    private val locationManager: LocationManager,
    private val userDirectory: UserDirectory,
    private val postCache: PostCache,
) : ViewModel() {

    private var selfUid: Long = 0

    /** 消息列表（自己发的 + 收到的），去重按 bc_id / 兜底键 */
    private val _messages = MutableStateFlow<List<PostBroadcast>>(emptyList())
    val messages: StateFlow<List<PostBroadcast>> = _messages.asStateFlow()

    /** 用户目录（供广播页解析 from_uid → 昵称/头像） */
    val users: StateFlow<Map<Long, UserInfo>> = userDirectory.users

    init {
        viewModelScope.launch {
            gatewayClient.broadcasts.collect { push -> onPush(push) }
        }
        viewModelScope.launch {
            gatewayClient.postResults.collect { ack -> onAck(ack) }
        }
        viewModelScope.launch {
            gatewayClient.postList.collect { resp -> onHistory(resp) }
        }
    }

    fun bind(uid: Long) {
        selfUid = uid
    }

    /** 拉附近近期广播历史 */
    fun refresh() {
        val loc = locationManager.lastLocation.value ?: return
        // TODO(联调)：拉取广播消息历史的请求-回包（POST_LIST_REQ/RESP）待与服务端联调
        gatewayClient.requestPostList(loc.latLng.longitude, loc.latLng.latitude)
    }

    /** ACK：用缓存内容重建「自己发的」消息；成功入列表，失败丢弃（toast 由地图页处理） */
    private fun onAck(ack: PostResp) {
        val req = postCache.remove(ack.clientBcId) ?: return
        if (ack.code != 0) return
        val msg = PostBroadcast(
            fromUid = selfUid,
            content = req.content,
            tags = req.tags,
            lng = req.lng,
            lat = req.lat,
            btype = req.btype,
            bcId = ack.bcId,
            ts = secToMs(ack.ts),
        )
        _messages.update { dedup(it + msg) }
    }

    private fun onPush(push: PostBroadcast) {
        val p = push.copy(ts = secToMs(push.ts))
        _messages.update { dedup(it + p) }
    }

    private fun onHistory(resp: PostListResp) {
        if (resp.code != 0) return
        val list = resp.list.map { m -> m.copy(ts = secToMs(m.ts)) }
        _messages.update { dedup(list + it) }
    }

    private fun dedup(list: List<PostBroadcast>): List<PostBroadcast> =
        list.distinctBy { dedupKey(it) }.takeLast(MAX_MESSAGES)

    /** bc_id 存在则用它去重；否则用 from_uid+ts+content 兜底 */
    private fun dedupKey(msg: PostBroadcast): String =
        msg.bcId?.let { "bc:$it" } ?: "nb:${msg.fromUid}:${msg.ts}:${msg.content}"

    /** 服务端时间戳为秒级，转成毫秒 */
    private fun secToMs(ts: Long): Long = if (ts > 0) ts * 1000 else ts

    companion object {
        private const val MAX_MESSAGES = 100

        fun factory(container: AppContainer): ViewModelProvider.Factory =
            object : ViewModelProvider.Factory {
                @Suppress("UNCHECKED_CAST")
                override fun <T : ViewModel> create(modelClass: Class<T>): T =
                    BroadcastViewModel(
                        container.gatewayClient,
                        container.locationManager,
                        container.userDirectory,
                        container.postCache,
                    ) as T
            }
    }
}
