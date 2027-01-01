package com.example.smartcampus.ui

import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Badge
import androidx.compose.material3.BadgedBox
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.lifecycle.viewmodel.compose.viewModel
import com.example.smartcampus.SmartCampusApp
import com.example.smartcampus.data.Session
import com.example.smartcampus.ui.auth.AuthViewModel
import com.example.smartcampus.ui.auth.LoginScreen
import com.example.smartcampus.ui.auth.RegisterScreen
import com.example.smartcampus.ui.broadcast.BroadcastScreen
import com.example.smartcampus.ui.broadcast.BroadcastViewModel
import com.example.smartcampus.ui.chat.ChatListScreen
import com.example.smartcampus.ui.chat.ChatScreen
import com.example.smartcampus.ui.chat.ChatViewModel
import com.example.smartcampus.ui.map.MapScreen
import com.example.smartcampus.ui.map.MapViewModel

/**
 * 顶层路由：未登录 → 登录/注册；已登录 → 地图主界面。
 */
@Composable
fun RootScreen() {
    val app = LocalContext.current.applicationContext as SmartCampusApp
    val container = app.container

    val authViewModel: AuthViewModel = viewModel(factory = AuthViewModel.factory(container))
    val mapViewModel: MapViewModel = viewModel(factory = MapViewModel.factory(container))

    val session by container.authRepository.session.collectAsState(initial = null)

    if (session == null) {
        AuthScreen(authViewModel)
    } else {
        val broadcastViewModel: BroadcastViewModel = viewModel(factory = BroadcastViewModel.factory(container))
        val chatViewModel: ChatViewModel = viewModel(factory = ChatViewModel.factory(container))
        MainScaffold(
            session = session!!,
            mapViewModel = mapViewModel,
            broadcastViewModel = broadcastViewModel,
            chatViewModel = chatViewModel,
        )
    }
}

@Composable
private fun MainScaffold(
    session: Session,
    mapViewModel: MapViewModel,
    broadcastViewModel: BroadcastViewModel,
    chatViewModel: ChatViewModel,
) {
    var selectedTab by rememberSaveable { mutableStateOf(0) }
    var chatInputFocused by remember { mutableStateOf(false) }
    val unread by chatViewModel.unread.collectAsState()
    val totalUnread = unread.values.sum()

    LaunchedEffect(session.uid) {
        chatViewModel.bind(session)
        broadcastViewModel.bind(session.uid)
    }

    // TODO(TEST): 测试环境——服务端预置会话 student1(27)↔bot_1(34)，联调后删除
    LaunchedEffect(Unit) { chatViewModel.seedConversation(34L, "bot", "jerry.jpg") }

    Scaffold(
        bottomBar = {
            if (!chatInputFocused) {
                NavigationBar {
                    NavigationBarItem(
                        selected = selectedTab == 0,
                        onClick = { selectedTab = 0 },
                        icon = { Text("🗺️") },
                        label = { Text("地图") },
                    )
                    NavigationBarItem(
                        selected = selectedTab == 1,
                        onClick = { selectedTab = 1 },
                        icon = { Text("📢") },
                        label = { Text("广播") },
                    )
                    NavigationBarItem(
                        selected = selectedTab == 2,
                        onClick = { selectedTab = 2 },
                        icon = {
                            BadgedBox(
                                badge = {
                                    if (totalUnread > 0) {
                                        Badge { Text(if (totalUnread > 99) "99+" else "$totalUnread") }
                                    }
                                },
                            ) {
                                Text("💬")
                            }
                        },
                        label = { Text("会话") },
                    )
                }
            }
        },
    ) { innerPadding ->
        val contentModifier = Modifier.padding(innerPadding)
        val openChat: (Long, String) -> Unit = { uid, nickname ->
            if (uid != session.uid) {
                chatViewModel.openConversation(uid, nickname)
                selectedTab = 2
            }
        }
        when (selectedTab) {
            0 -> MapScreen(session, mapViewModel, contentModifier, onOpenChat = openChat)
            1 -> BroadcastScreen(
                broadcastViewModel,
                contentModifier,
                onOpenChat = openChat,
            )
            else -> ChatTab(
                chatViewModel,
                contentModifier,
                onInputFocusChanged = { chatInputFocused = it },
            )
        }
    }
}

@Composable
private fun ChatTab(
    viewModel: ChatViewModel,
    modifier: Modifier,
    onInputFocusChanged: (Boolean) -> Unit,
) {
    val activePeer by viewModel.activePeer.collectAsState()
    val peer = activePeer
    if (peer == null) {
        ChatListScreen(viewModel, modifier)
    } else {
        ChatScreen(
            viewModel,
            peer,
            onBack = { viewModel.closeConversation() },
            modifier,
            onInputFocusChanged = onInputFocusChanged,
        )
    }
}

@Composable
private fun AuthScreen(viewModel: AuthViewModel) {
    var showRegister by rememberSaveable { mutableStateOf(false) }
    if (showRegister) {
        RegisterScreen(viewModel, onBackToLogin = { showRegister = false })
    } else {
        LoginScreen(viewModel, onGoRegister = { showRegister = true })
    }
}
