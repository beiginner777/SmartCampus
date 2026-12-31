package com.example.smartcampus.ui

import androidx.compose.foundation.layout.padding
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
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
        MainScaffold(
            session = session!!,
            mapViewModel = mapViewModel,
            broadcastViewModel = broadcastViewModel,
        )
    }
}

@Composable
private fun MainScaffold(
    session: Session,
    mapViewModel: MapViewModel,
    broadcastViewModel: BroadcastViewModel,
) {
    var selectedTab by rememberSaveable { mutableStateOf(0) }
    Scaffold(
        bottomBar = {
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
            }
        },
    ) { innerPadding ->
        val contentModifier = Modifier.padding(innerPadding)
        when (selectedTab) {
            0 -> MapScreen(session, mapViewModel, contentModifier)
            else -> BroadcastScreen(broadcastViewModel, contentModifier)
        }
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
