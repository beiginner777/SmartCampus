#include "binder.h"

#include "pg_pool.h"
#include "redis_pool.h"
#include "snowflake_id.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace mainnode {

namespace {

// 雪花 ID 生成器（Lua 加锁串行，非线程安全但安全）
common::SnowflakeId g_snowflake;

// chat.gen_msg_id() -> 雪花 ID 字符串（64 位超 Lua double 精度，用字符串）
int lua_chat_gen_msg_id(lua_State* L) {
    uint64_t id = g_snowflake.next();
    lua_pushstring(L, std::to_string(id).c_str());
    return 1;
}

// chat.find_or_create_thread(uid1, uid2) -> thread_id
int lua_chat_find_or_create_thread(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->pg) {
        lua_pushnil(L);
        return 1;
    }
    uint64_t u1 = static_cast<uint64_t>(luaL_checkinteger(L, 1));
    uint64_t u2 = static_cast<uint64_t>(luaL_checkinteger(L, 2));
    uint64_t user1 = std::min(u1, u2);
    uint64_t user2 = std::max(u1, u2);
    std::string s1 = std::to_string(user1);
    std::string s2 = std::to_string(user2);

    try {
        auto conn = ctx->pg->acquire();
        auto res = conn.query(
            "SELECT thread_id FROM privatechat WHERE user1_id=$1 AND user2_id=$2", {s1, s2});
        if (res.rows() > 0) {
            lua_pushinteger(L, std::stoll(res.value(0, 0)));
            return 1;
        }
        // 查不到，建会话（chatthread + privatechat）
        auto ins = conn.query("INSERT INTO chatthread(type) VALUES(0) RETURNING id", {});
        int64_t thread_id = std::stoll(ins.value(0, 0));
        conn.execute("INSERT INTO privatechat(thread_id, user1_id, user2_id) VALUES($1,$2,$3)",
                     {std::to_string(thread_id), s1, s2});
        lua_pushinteger(L, thread_id);
        return 1;
    } catch (const std::exception&) {
        // 并发重复建（唯一约束冲突），重查
        auto conn = ctx->pg->acquire();
        auto res = conn.query(
            "SELECT thread_id FROM privatechat WHERE user1_id=$1 AND user2_id=$2", {s1, s2});
        if (res.rows() > 0) {
            lua_pushinteger(L, std::stoll(res.value(0, 0)));
            return 1;
        }
        lua_pushnil(L);
        return 1;
    }
}

// chat.is_online(uid) -> bool（查 gate 写的路由表 conn:{uid}）
int lua_chat_is_online(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->redis) {
        lua_pushboolean(L, 0);
        return 1;
    }
    uint64_t uid = static_cast<uint64_t>(luaL_checkinteger(L, 1));
    auto v = ctx->redis->get("conn:" + std::to_string(uid));
    lua_pushboolean(L, v.has_value() ? 1 : 0);
    return 1;
}

// chat.history(thread_id, before_msg_id, limit) -> messages 数组（按 message_id 升序）
int lua_chat_history(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->pg) {
        lua_pushnil(L);
        return 1;
    }
    int64_t thread_id = static_cast<int64_t>(luaL_checkinteger(L, 1));
    const char* before = luaL_optstring(L, 2, "0");
    int limit = static_cast<int>(luaL_optinteger(L, 3, 50));

    try {
        auto conn = ctx->pg->acquire();
        auto res = conn.query(
            "SELECT message_id, sender_id, content, message_type, created_at "
            "FROM chatmessage WHERE thread_id=$1 AND message_id>$2::bigint "
            "ORDER BY message_id ASC LIMIT $3",
            {std::to_string(thread_id), std::string(before), std::to_string(limit)});
        lua_newtable(L);
        for (int i = 0; i < res.rows(); ++i) {
            lua_newtable(L);
            lua_pushstring(L, res.value(i, 0));  // message_id（雪花字符串）
            lua_setfield(L, -2, "message_id");
            lua_pushinteger(L, std::stoll(res.value(i, 1)));  // sender_id
            lua_setfield(L, -2, "sender_id");
            lua_pushstring(L, res.value(i, 2));  // content
            lua_setfield(L, -2, "content");
            lua_pushinteger(L, std::stoll(res.value(i, 3)));  // message_type
            lua_setfield(L, -2, "message_type");
            lua_pushstring(L, res.value(i, 4));  // created_at
            lua_setfield(L, -2, "created_at");
            lua_rawseti(L, -2, i + 1);
        }
        return 1;
    } catch (const std::exception&) {
        lua_pushnil(L);
        return 1;
    }
}

}  // namespace

void register_chat_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_chat_gen_msg_id);
    lua_setfield(L, -2, "gen_msg_id");
    lua_pushcfunction(L, lua_chat_find_or_create_thread);
    lua_setfield(L, -2, "find_or_create_thread");
    lua_pushcfunction(L, lua_chat_is_online);
    lua_setfield(L, -2, "is_online");
    lua_pushcfunction(L, lua_chat_history);
    lua_setfield(L, -2, "history");
    lua_setglobal(L, "chat");
}

}  // namespace mainnode
