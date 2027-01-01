package com.example.smartcampus.ui.map

import androidx.lifecycle.ViewModel
import androidx.lifecycle.ViewModelProvider
import androidx.lifecycle.viewModelScope
import com.example.smartcampus.data.AuthRepository
import com.example.smartcampus.data.PostCache
import com.example.smartcampus.data.Session
import com.example.smartcampus.data.SettingsRepository
import com.example.smartcampus.network.dto.NearbyUser
import com.example.smartcampus.network.dto.PostReportReq
import com.example.smartcampus.di.AppContainer
import com.example.smartcampus.location.LocationManager
import com.example.smartcampus.location.LocationPoint
import com.example.smartcampus.network.ConnectionState
import com.example.smartcampus.network.GatewayClient
import com.example.smartcampus.network.GatewayEvent
import com.example.smartcampus.network.GatewayState
import kotlinx.coroutines.delay
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import java.util.UUID

/** 一条气泡：uid 对应的头像旁显示内容，3s 后自动消失 */
data class Bubble(val content: String, val tags: List<String>)

/**
 * 地图界面 ViewModel：会话连接 + 持续定位 + 坐标上报 + 附近用户展示。
 */
class MapViewModel(
    private val gatewayClient: GatewayClient,
    private val authRepository: AuthRepository,
    private val settingsRepository: SettingsRepository,
    private val locationManager: LocationManager,
    private val postCache: PostCache,
) : ViewModel() {

    /** 会话层状态 */
    val gatewayState: StateFlow<GatewayState> = gatewayClient.state

    /** 传输层连接状态 */
    val connectionState: StateFlow<ConnectionState> = gatewayClient.connectionState

    /** 附近在线用户（uid → 用户） */
    val presence: StateFlow<Map<Long, NearbyUser>> = gatewayClient.presence

    /** 我的当前位置 + 精度（持续定位结果，用于地图居中 + 我的位置点 + 误差展示） */
    private val _myLocation = MutableStateFlow<LocationPoint?>(null)
    val myLocation: StateFlow<LocationPoint?> = _myLocation.asStateFlow()

    private val _kickMessage = MutableStateFlow<String?>(null)
    val kickMessage: StateFlow<String?> = _kickMessage.asStateFlow()

    /** 气泡：uid → 气泡内容（3s 后自动移除） */
    private val _bubbles = MutableStateFlow<Map<Long, Bubble>>(emptyMap())
    val bubbles: StateFlow<Map<Long, Bubble>> = _bubbles.asStateFlow()

    /** 发布气泡结果提示（一次性，供 UI toast） */
    private val _postResultMessage = MutableStateFlow<String?>(null)
    val postResultMessage: StateFlow<String?> = _postResultMessage.asStateFlow()

    private var selfUid: Long = 0
    private var connectedToken: String? = null
    private var locationJob: Job? = null

    init {
        viewModelScope.launch {
            gatewayClient.events.collect { ev ->
                when (ev) {
                    is GatewayEvent.Kicked -> _kickMessage.value = ev.reason
                    is GatewayEvent.AuthFailed -> _kickMessage.value = "鉴权失败：${ev.msg}"
                }
            }
        }
        viewModelScope.launch {
            gatewayClient.broadcasts.collect { b -> showBubble(b.fromUid, Bubble(b.content, b.tags)) }
        }
        viewModelScope.launch {
            gatewayClient.postResults.collect { resp ->
                _postResultMessage.value = if (resp.code == 0) "发布成功" else "发布失败"
            }
        }
    }

    /** 用当前会话连网关（幂等：同一 token 不重复连） */
    fun connect(session: Session) {
        if (connectedToken == session.token) return
        connectedToken = session.token
        selfUid = session.uid
        viewModelScope.launch {
            val config = settingsRepository.serverConfig.first()
            gatewayClient.connect(config.host, config.gatewayPort, session.token)
        }
    }

    fun logout() {
        connectedToken = null
        stopLocation()
        viewModelScope.launch {
            gatewayClient.logout()
            authRepository.clear()
        }
    }

    /** 开始持续定位并把坐标上报到网关（sendPosition 内部只在已鉴权时才发） */
    fun startLocation() {
        if (locationJob != null) return
        locationJob = viewModelScope.launch {
            locationManager.locations.collect { point ->
                _myLocation.value = point
                gatewayClient.sendPosition(point.latLng.longitude, point.latLng.latitude)
            }
        }
        locationManager.start()
    }

    fun stopLocation() {
        locationJob?.cancel()
        locationJob = null
        locationManager.stop()
    }

    fun dismissKick() {
        _kickMessage.value = null
    }

    /** 发布广播（带当前坐标 + btype）；缓存 client_bc_id 供广播页 ACK 后展示，并让自己的头像旁显示 3s */
    fun sendPost(content: String, tags: List<String>, btype: Int) {
        val loc = _myLocation.value
        if (loc == null) {
            _postResultMessage.value = "定位未就绪，稍后再试"
            return
        }
        val clientBcId = UUID.randomUUID().toString()
        val req = PostReportReq(clientBcId, content, tags, loc.latLng.longitude, loc.latLng.latitude, btype)
        postCache.put(clientBcId, req)
        gatewayClient.sendPost(req)
        showBubble(selfUid, Bubble(content, tags))
    }

    fun dismissPostResult() {
        _postResultMessage.value = null
    }

    private fun showBubble(uid: Long, bubble: Bubble) {
        _bubbles.update { it + (uid to bubble) }
        viewModelScope.launch {
            delay(BUBBLE_DURATION_MS)
            _bubbles.update { it - uid }
        }
    }

    companion object {
        private const val BUBBLE_DURATION_MS = 3_000L

        fun factory(container: AppContainer): ViewModelProvider.Factory =
            object : ViewModelProvider.Factory {
                @Suppress("UNCHECKED_CAST")
                override fun <T : ViewModel> create(modelClass: Class<T>): T =
                    MapViewModel(
                        container.gatewayClient,
                        container.authRepository,
                        container.settingsRepository,
                        container.locationManager,
                        container.postCache,
                    ) as T
            }
    }
}
