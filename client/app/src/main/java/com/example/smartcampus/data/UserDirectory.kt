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
 * TODO(预留)：用户第一次进入新格子时，向 server 请求所在格子的所有用户信息（nickname + icon），
 *            统一写到这里；同时接收服务端推送的 uid-nickname-icon 广播（该功能服务端 / 客户端均未实现）。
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
