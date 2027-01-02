package com.example.smartcampus.ui.chat

import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.Badge
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import com.example.smartcampus.network.dto.ChatMessage
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * 会话列表页：展示所有单聊会话（按最后一条消息时间倒序），带头像 + 未读红点。
 */
@Composable
fun ChatListScreen(viewModel: ChatViewModel, modifier: Modifier = Modifier) {
    val conversations by viewModel.conversations.collectAsState()
    val users by viewModel.users.collectAsState()
    val unread by viewModel.unread.collectAsState()

    Column(modifier.fillMaxSize()) {
        Text(
            text = "会话",
            modifier = Modifier.padding(16.dp),
            style = MaterialTheme.typography.titleLarge,
        )

        val peers = conversations.entries.sortedByDescending { it.value.lastOrNull()?.ts ?: 0L }
        if (peers.isEmpty()) {
            Text(
                text = "暂无会话，从广播页点消息发起聊天",
                modifier = Modifier.padding(16.dp),
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        } else {
            LazyColumn(Modifier.fillMaxSize()) {
                items(peers) { (peerUid, msgs) ->
                    val info = users[peerUid]
                    ConversationItem(
                        peerUid = peerUid,
                        nickname = info?.nickname ?: "",
                        icon = info?.icon ?: "",
                        last = msgs.lastOrNull(),
                        unreadCount = unread[peerUid] ?: 0,
                        onClick = { viewModel.openConversation(peerUid) },
                    )
                    HorizontalDivider()
                }
            }
        }
    }
}

@Composable
private fun ConversationItem(
    peerUid: Long,
    nickname: String,
    icon: String,
    last: ChatMessage?,
    unreadCount: Int,
    onClick: () -> Unit,
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clickable(onClick = onClick)
            .padding(horizontal = 16.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        CircularAvatar(icon, nickname, 48.dp)
        Spacer(Modifier.width(12.dp))
        Column(Modifier.weight(1f)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text(
                    text = nickname.ifBlank { "用户$peerUid" },
                    style = MaterialTheme.typography.titleMedium,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                    modifier = Modifier.weight(1f),
                )
                Text(
                    text = formatTime(last?.ts ?: 0),
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
                if (unreadCount > 0) {
                    Spacer(Modifier.width(8.dp))
                    Badge {
                        Text(if (unreadCount > 99) "99+" else "$unreadCount")
                    }
                }
            }
            Spacer(Modifier.height(2.dp))
            Text(
                text = last?.content ?: "",
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
        }
    }
}

private fun formatTime(ts: Long): String {
    if (ts <= 0) return ""
    return SimpleDateFormat("HH:mm", Locale.getDefault()).format(Date(ts))
}
