package com.example.smartcampus.ui.chat

import androidx.lifecycle.ViewModel
import androidx.lifecycle.ViewModelProvider
import androidx.lifecycle.viewModelScope
import com.example.smartcampus.data.Session
import com.example.smartcampus.data.UserDirectory
import com.example.smartcampus.data.UserInfo
import com.example.smartcampus.di.AppContainer
import com.example.smartcampus.network.GatewayClient
import com.example.smartcampus.network.dto.ChatHistoryResp
import com.example.smartcampus.network.dto.ChatMessage
import com.example.smartcampus.network.dto.ChatRecv
import com.example.smartcampus.network.dto.ChatSendResp
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import java.util.UUID

/**
 * 单聊 ViewModel：会话列表 + 当前会话消息（纯内存，不落 Room）。
 *
 * - [conversations]：peer uid → 消息列表（历史 + 实时收发累积）
 * - [peerNames]：peer uid → 昵称（来自 [UserDirectory]，当前由 presence / 广播填充）
 * - [activePeer]：当前打开的会话（null 表示在会话列表页）
 * - thread_id 映射：客户端发 0 表示新建会话，服务端通过 ACK / 推送 / 历史回真实 thread_id
 */
class ChatViewModel(
    private val gatewayClient: GatewayClient,
    private val userDirectory: UserDirectory,
) : ViewModel() {

    private val _selfUid = MutableStateFlow(0L)
    val selfUid: StateFlow<Long> = _selfUid.asStateFlow()

    private val _conversations = MutableStateFlow<Map<Long, List<ChatMessage>>>(emptyMap())
    val conversations: StateFlow<Map<Long, List<ChatMessage>>> = _conversations.asStateFlow()

    val users: StateFlow<Map<Long, UserInfo>> = userDirectory.users

    private val _activePeer = MutableStateFlow<Long?>(null)
    val activePeer: StateFlow<Long?> = _activePeer.asStateFlow()

    private val _toastMessage = MutableStateFlow<String?>(null)
    val toastMessage: StateFlow<String?> = _toastMessage.asStateFlow()

    /** 每个会话的未读消息数（peer uid → 未读数） */
    private val _unread = MutableStateFlow<Map<Long, Int>>(emptyMap())
    val unread: StateFlow<Map<Long, Int>> = _unread.asStateFlow()

    // peer uid → thread_id（服务端会话 id；0 表示尚未建立会话）
    private val peerThreadIds = mutableMapOf<Long, Long>()
    // client_msg_id → peer uid（发送后待 ACK 回 thread_id 时反查）
    private val pendingByClientMsgId = mutableMapOf<String, Long>()

    init {
        viewModelScope.launch {
            gatewayClient.chatRecv.collect { m -> onRecv(m) }
        }
        viewModelScope.launch {
            gatewayClient.chatHistory.collect { resp -> onHistory(resp) }
        }
        viewModelScope.launch {
            gatewayClient.chatSendResult.collect { resp -> onSendAck(resp) }
        }
        // 附近用户 presence（nearby 全量 + USER_ENTER 增量，均带 nickname+icon）填充用户目录
        viewModelScope.launch {
            gatewayClient.presence.collect { map ->
                map.forEach { (uid, user) -> userDirectory.put(uid, user.nickname, user.icon) }
            }
        }
    }

    fun bind(session: Session) {
        _selfUid.value = session.uid
        userDirectory.put(session.uid, session.nickname)
    }

    /** 打开与 [peerUid] 的会话并拉历史；[nickname]/[icon] 写入用户目录 */
    fun openConversation(peerUid: Long, nickname: String = "", icon: String = "") {
        _activePeer.value = peerUid
        userDirectory.put(peerUid, nickname, icon)
        // TODO：拉取聊天消息历史（CHAT_HISTORY_REQ/RESP），留到后续与本地持久化一起实现
        gatewayClient.requestChatHistory(peerUid)
        _unread.update { it - peerUid }  // 进入会话，清未读
    }

    fun closeConversation() {
        _activePeer.value = null
    }

    /** 发送消息：thread_id=0 表示新建会话，本地乐观追加 + 发 CHAT_SEND_REQ */
    fun sendMessage(peerUid: Long, content: String) {
        val clientMsgId = UUID.randomUUID().toString()
        val threadId = peerThreadIds[peerUid] ?: 0L
        pendingByClientMsgId[clientMsgId] = peerUid
        val msg = ChatMessage(
            msgId = "",
            fromUid = _selfUid.value,
            toUid = peerUid,
            threadId = threadId,
            content = content,
            clientMsgId = clientMsgId,
            status = 0,
            msgType = 0,
            ts = System.currentTimeMillis(),
        )
        _conversations.update { it + (peerUid to ((it[peerUid] ?: emptyList()) + msg)) }
        gatewayClient.sendChatMsg(peerUid, threadId, clientMsgId, content, msgType = 0)
    }

    fun dismissToast() {
        _toastMessage.value = null
    }

    /**
     * 测试/联调用：预置一个会话到会话列表（不拉历史，点进去时再拉）。
     * TODO(TEST): 联调后删除。
     */
    fun seedConversation(peerUid: Long, nickname: String, icon: String = "") {
        userDirectory.put(peerUid, nickname, icon)
        _conversations.update { map ->
            if (map.containsKey(peerUid)) map else map + (peerUid to emptyList())
        }
    }

    private fun onRecv(m: ChatRecv) {
        val msg = ChatMessage(
            msgId = m.msgId,
            fromUid = m.fromUid,
            toUid = _selfUid.value,
            threadId = m.threadId,
            content = m.content,
            clientMsgId = "",
            status = 0,
            msgType = m.msgType,
            ts = secToMs(m.ts),  // 服务端秒级时间戳 → 毫秒
        )
        if (m.threadId != 0L) peerThreadIds[m.fromUid] = m.threadId
        _conversations.update { it + (m.fromUid to append(it[m.fromUid] ?: emptyList(), msg)) }
        // 不在当前会话时，未读 +1
        if (_activePeer.value != m.fromUid) {
            _unread.update { it + (m.fromUid to ((it[m.fromUid] ?: 0) + 1)) }
        }
    }

    private fun onHistory(resp: ChatHistoryResp) {
        if (resp.code != 0) return
        if (resp.threadId != 0L) peerThreadIds[resp.toUid] = resp.threadId
        val list = resp.list.map { m -> m.copy(ts = secToMs(m.ts)) }
        _conversations.update { it + (resp.toUid to merge(list, it[resp.toUid] ?: emptyList())) }
    }

    private fun onSendAck(resp: ChatSendResp) {
        val peerUid = pendingByClientMsgId.remove(resp.clientMsgId)
        if (resp.code == 0) {
            if (resp.threadId != 0L && peerUid != null) {
                peerThreadIds[peerUid] = resp.threadId
            }
            // 用服务端权威 ts/msg_id 回填乐观消息（以服务端为准）
            if (peerUid != null) {
                _conversations.update { map ->
                    val list = map[peerUid] ?: return@update map
                    map + (peerUid to list.map { m ->
                        if (m.clientMsgId == resp.clientMsgId) m.copy(msgId = resp.msgId, ts = secToMs(resp.ts)) else m
                    })
                }
            }
        } else {
            _toastMessage.value = resp.msg.ifBlank { "发送失败" }
        }
    }

    /** 追加并按唯一键去重（服务端 msg_id 优先，本地乐观消息用 client_msg_id） */
    private fun append(list: List<ChatMessage>, msg: ChatMessage): List<ChatMessage> =
        (list + msg).distinctBy { dedupKey(it) }

    /** 历史在前、本地在后，去重 */
    private fun merge(history: List<ChatMessage>, local: List<ChatMessage>): List<ChatMessage> =
        (history + local).distinctBy { dedupKey(it) }

    private fun dedupKey(msg: ChatMessage): String =
        if (msg.msgId.isNotEmpty()) msg.msgId else msg.clientMsgId

    /** 服务端时间戳为秒级，转成毫秒（本地乐观消息已是毫秒，无需转换） */
    private fun secToMs(ts: Long): Long = if (ts > 0) ts * 1000 else ts

    companion object {
        fun factory(container: AppContainer): ViewModelProvider.Factory =
            object : ViewModelProvider.Factory {
                @Suppress("UNCHECKED_CAST")
                override fun <T : ViewModel> create(modelClass: Class<T>): T =
                    ChatViewModel(container.gatewayClient, container.userDirectory) as T
            }
    }
}
