package com.example.smartcampus.ui.broadcast

import androidx.lifecycle.ViewModel
import androidx.lifecycle.ViewModelProvider
import androidx.lifecycle.viewModelScope
import com.example.smartcampus.di.AppContainer
import com.example.smartcampus.location.LocationManager
import com.example.smartcampus.network.GatewayClient
import com.example.smartcampus.network.dto.PostBroadcast
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch

/**
 * 广播页 ViewModel：附近气泡消息流（拉历史 + 实时广播增量）。
 *
 * 消息在 RootScreen 层持有（Activity 作用域），切 tab 不重建；
 * 拉历史与实时广播用 msgId 去重合并。
 */
class BroadcastViewModel(
    private val gatewayClient: GatewayClient,
    private val locationManager: LocationManager,
) : ViewModel() {

    /** 消息列表（累积顺序，最新在后；去重按 msgId；上限 [MAX_MESSAGES] 条） */
    private val _messages = MutableStateFlow<List<PostBroadcast>>(emptyList())
    val messages: StateFlow<List<PostBroadcast>> = _messages.asStateFlow()

    init {
        // 实时广播增量
        viewModelScope.launch {
            gatewayClient.broadcasts.collect { b -> _messages.update { add(it, listOf(b)) } }
        }
        // 拉历史结果（合并去重）
        viewModelScope.launch {
            gatewayClient.postList.collect { resp ->
                if (resp.code == 0) _messages.update { add(it, resp.list) }
            }
        }
    }

    /** 拉取附近近期消息历史（用最近一次定位） */
    fun refresh() {
        val loc = locationManager.lastLocation.value ?: return
        gatewayClient.requestPostList(loc.latLng.longitude, loc.latLng.latitude)
    }

    /** 追加去重：现有在前、新来在后，按 msgId 去重，截断到上限 */
    private fun add(acc: List<PostBroadcast>, incoming: List<PostBroadcast>): List<PostBroadcast> =
        (acc + incoming).distinctBy { it.msgId }.takeLast(MAX_MESSAGES)

    companion object {
        private const val MAX_MESSAGES = 100

        fun factory(container: AppContainer): ViewModelProvider.Factory =
            object : ViewModelProvider.Factory {
                @Suppress("UNCHECKED_CAST")
                override fun <T : ViewModel> create(modelClass: Class<T>): T =
                    BroadcastViewModel(container.gatewayClient, container.locationManager) as T
            }
    }
}
