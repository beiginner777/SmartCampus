package com.example.smartcampus.ui.broadcast

import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.Button
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.example.smartcampus.network.dto.PostBroadcast
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * 广播页：展示附近用户发布的广播消息（自己 + 别人），拉历史 + 实时推送增量。
 */
@Composable
fun BroadcastScreen(
    viewModel: BroadcastViewModel,
    modifier: Modifier = Modifier,
    onOpenChat: (uid: Long, nickname: String) -> Unit = { _, _ -> },
) {
    val messages by viewModel.messages.collectAsState()
    val users by viewModel.users.collectAsState()

    LaunchedEffect(Unit) { viewModel.refresh() }

    Column(modifier.fillMaxSize()) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(16.dp),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text("广播", style = MaterialTheme.typography.titleLarge)
            Button(onClick = viewModel::refresh) { Text("刷新") }
        }

        if (messages.isEmpty()) {
            Text(
                text = "暂无消息，点「刷新」拉取附近广播",
                modifier = Modifier.padding(16.dp),
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        } else {
            LazyColumn(Modifier.fillMaxSize()) {
                items(messages.reversed()) { msg ->
                    val nickname = users[msg.fromUid]?.nickname ?: ""
                    BroadcastItem(
                        msg = msg,
                        nickname = nickname,
                        onClick = { onOpenChat(msg.fromUid, nickname) },
                    )
                    HorizontalDivider()
                }
            }
        }
    }
}

/** 单条广播消息：昵称 + 类型 + 时间 + 内容 + 标签 */
@Composable
private fun BroadcastItem(msg: PostBroadcast, nickname: String, onClick: () -> Unit) {
    Column(
        Modifier
            .fillMaxWidth()
            .clickable(onClick = onClick)
            .padding(16.dp)
    ) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    text = nickname.ifBlank { "用户${msg.fromUid}" },
                    style = MaterialTheme.typography.titleSmall,
                )
                Spacer(Modifier.width(8.dp))
                Text(
                    text = if (msg.btype == 0) "邻近" else "区域",
                    style = MaterialTheme.typography.labelSmall,
                    color = if (msg.btype == 0) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.tertiary,
                )
            }
            Text(
                text = formatTime(msg.ts),
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
        Text(text = msg.content, style = MaterialTheme.typography.bodyMedium)
        if (msg.tags.isNotEmpty()) {
            Text(
                text = msg.tags.joinToString(prefix = "#", separator = " #"),
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.primary,
            )
        }
    }
}

/** 时间戳 → HH:mm（ts 为 epoch 毫秒，<=0 视为无时间） */
private fun formatTime(ts: Long): String {
    if (ts <= 0) return ""
    return SimpleDateFormat("HH:mm", Locale.getDefault()).format(Date(ts))
}
