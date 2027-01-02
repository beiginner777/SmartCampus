package com.example.smartcampus.data

import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update

/** 用户信息：昵称 + 头像标识（icon 为头像 URL/文件名，当前仅记录，头像展示暂用昵称生成） */
data class UserInfo(
    val nickname: String,
    val icon: String,
)

/**
 * 用户目录：uid → [UserInfo]（昵称 + 头像），供聊天 / 广播等场景展示。
 *
 * 当前来源：附近用户 presence + 气泡广播（增量写入）。
 *
 * collect GatewayClient.present 更新 UserDirectory
 */
class UserDirectory {

    private val _users = MutableStateFlow<Map<Long, UserInfo>>(emptyMap())
    val users: StateFlow<Map<Long, UserInfo>> = _users.asStateFlow()

    fun put(uid: Long, nickname: String, icon: String = "") {
        if (nickname.isBlank() && icon.isBlank()) return
        _users.update { map ->
            val existing = map[uid]
            map + (uid to UserInfo(
                nickname = nickname.ifBlank { existing?.nickname ?: "" },
                icon = icon.ifBlank { existing?.icon ?: "" },
            ))
        }
    }
}
