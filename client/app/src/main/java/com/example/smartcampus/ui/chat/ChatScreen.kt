package com.example.smartcampus.ui.chat

import android.content.Context
import android.graphics.BitmapFactory
import android.widget.Toast
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.Button
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import com.example.smartcampus.network.dto.ChatMessage

/**
 * 单聊窗口：顶栏（返回 + 昵称）+ 消息列表（含头像）+ 输入发送。
 */
@Composable
fun ChatScreen(
    viewModel: ChatViewModel,
    peerUid: Long,
    onBack: () -> Unit,
    modifier: Modifier = Modifier,
    onInputFocusChanged: (Boolean) -> Unit = {},
) {
    val conversations by viewModel.conversations.collectAsState()
    val users by viewModel.users.collectAsState()
    val selfUid by viewModel.selfUid.collectAsState()
    val toastMessage by viewModel.toastMessage.collectAsState()
    val messages = conversations[peerUid] ?: emptyList()
    val peerName = users[peerUid]?.nickname ?: "用户$peerUid"
    var input by remember { mutableStateOf("") }
    val listState = rememberLazyListState()
    val context = LocalContext.current

    // 离开会话时复位输入框焦点状态，避免底栏一直隐藏
    DisposableEffect(Unit) {
        onDispose { onInputFocusChanged(false) }
    }

    // 新消息自动滚到底部
    LaunchedEffect(messages.size) {
        if (messages.isNotEmpty()) listState.scrollToItem(messages.lastIndex)
    }
    // 发送失败 toast
    LaunchedEffect(toastMessage) {
        toastMessage?.let {
            Toast.makeText(context, it, Toast.LENGTH_SHORT).show()
            viewModel.dismissToast()
        }
    }

    Column(modifier.fillMaxSize()) {
        // 顶栏
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 8.dp, vertical = 4.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TextButton(onClick = onBack) { Text("←") }
            Text(peerName, Modifier.weight(1f), style = MaterialTheme.typography.titleMedium)
        }
        HorizontalDivider()

        // 消息列表
        LazyColumn(state = listState, modifier = Modifier.weight(1f)) {
            items(messages) { msg ->
                val sender = users[msg.fromUid]
                ChatBubble(
                    msg,
                    isMine = msg.fromUid == selfUid,
                    nickname = sender?.nickname ?: "用户${msg.fromUid}",
                    icon = sender?.icon ?: "",
                )
            }
        }
        HorizontalDivider()

        // 输入框
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(8.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            OutlinedTextField(
                value = input,
                onValueChange = { input = it },
                modifier = Modifier
                    .weight(1f)
                    .onFocusChanged { onInputFocusChanged(it.isFocused) },
                placeholder = { Text("发消息...") },
                maxLines = 3,
            )
            Button(
                onClick = {
                    viewModel.sendMessage(peerUid, input.trim())
                    input = ""
                },
                enabled = input.isNotBlank(),
                modifier = Modifier.padding(start = 8.dp),
            ) { Text("发送") }
        }
    }
}

/** 单条消息：自己发的头像在右、对方头像在左 */
@Composable
private fun ChatBubble(msg: ChatMessage, isMine: Boolean, nickname: String, icon: String) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(horizontal = 12.dp, vertical = 4.dp),
        horizontalArrangement = if (isMine) Arrangement.End else Arrangement.Start,
        verticalAlignment = Alignment.Bottom,
    ) {
        if (isMine) {
            BubbleContent(msg, isMine)
            Spacer(Modifier.width(8.dp))
            CircularAvatar(icon, nickname)
        } else {
            CircularAvatar(icon, nickname)
            Spacer(Modifier.width(8.dp))
            BubbleContent(msg, isMine)
        }
    }
}

@Composable
private fun BubbleContent(msg: ChatMessage, isMine: Boolean) {
    Surface(
        shape = MaterialTheme.shapes.medium,
        color = if (isMine) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.surfaceVariant,
    ) {
        Text(
            text = msg.content,
            modifier = Modifier.padding(horizontal = 12.dp, vertical = 8.dp),
            color = if (isMine) MaterialTheme.colorScheme.onPrimary else MaterialTheme.colorScheme.onSurface,
        )
    }
}

/**
 * 圆形头像：优先加载本地 `res/drawable/[icon]`（去掉扩展名）；不存在则回落 `res/drawable/default`；
 * 仍不存在则用昵称生成（首字符 + 背景色）。
 */
@Composable
fun CircularAvatar(icon: String, nickname: String, size: Dp = 36.dp) {
    val context = LocalContext.current
    val drawableId = remember(icon) { resolveDrawableId(context, icon) }
    val bitmap = remember(drawableId) {
        if (drawableId != 0) BitmapFactory.decodeResource(context.resources, drawableId) else null
    }
    if (bitmap != null) {
        Image(
            bitmap = bitmap.asImageBitmap(),
            contentDescription = "头像",
            modifier = Modifier
                .size(size)
                .clip(CircleShape),
            contentScale = ContentScale.Crop,
        )
    } else {
        val color = Color((nickname.hashCode() and 0xFFFFFF) or 0xFF000000.toInt())
        Box(
            modifier = Modifier
                .size(size)
                .clip(CircleShape)
                .background(color),
            contentAlignment = Alignment.Center,
        ) {
            Text(
                text = if (nickname.isNotEmpty()) nickname.substring(0, 1) else "?",
                color = Color.White,
                style = MaterialTheme.typography.titleSmall,
            )
        }
    }
}

/** 解析 drawable id：icon 优先，找不到回落 default，仍找不到返回 0 */
private fun resolveDrawableId(context: Context, iconName: String): Int {
    if (iconName.isNotBlank()) {
        val base = iconName.substringBeforeLast('.')
        val id = context.resources.getIdentifier(base, "drawable", context.packageName)
        if (id != 0) return id
    }
    return context.resources.getIdentifier("default_avatar", "drawable", context.packageName)
}
