#include "binder.h"

#include "pg_pool.h"

#include <string>
#include <vector>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace workernode {

namespace {

// db.insert_chat_message(message_id, thread_id, sender_id, recv_id, content, message_type, client_msg_id, created_at) -> ok
// message_id 为雪花 ID 字符串（64 位）；client_msg_id 空时用 message_id 兜底（保证唯一键非空）；
// created_at 为服务端权威秒级时间戳（main 生成），0 时用数据库 now() 兜底。
int lua_db_insert_chat_message(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->pg) {
        lua_pushboolean(L, 0);
        return 1;
    }
    const char* message_id = luaL_checkstring(L, 1);
    int64_t thread_id = static_cast<int64_t>(luaL_checkinteger(L, 2));
    int64_t sender_id = static_cast<int64_t>(luaL_checkinteger(L, 3));
    int64_t recv_id = static_cast<int64_t>(luaL_checkinteger(L, 4));
    const char* content = luaL_checkstring(L, 5);
    int message_type = static_cast<int>(luaL_optinteger(L, 6, 0));
    const char* client_msg_id = luaL_optstring(L, 7, "");
    int64_t created_at = static_cast<int64_t>(luaL_optinteger(L, 8, 0));
    std::string cid = (client_msg_id && client_msg_id[0]) ? client_msg_id : message_id;

    try {
        auto conn = ctx->pg->acquire();
        conn.execute(
            "INSERT INTO chatmessage(message_id, thread_id, sender_id, recv_id, content, message_type, client_msg_id, created_at) "
            "VALUES($1, $2, $3, $4, $5, $6, $7, "
            "CASE WHEN $8::bigint = 0 THEN now() ELSE to_timestamp($8::double precision) END)",
            {std::string(message_id), std::to_string(thread_id), std::to_string(sender_id),
             std::to_string(recv_id), std::string(content), std::to_string(message_type), cid,
             std::to_string(created_at)});
        lua_pushboolean(L, 1);
        return 1;
    } catch (const std::exception&) {
        lua_pushboolean(L, 0);
        return 1;
    }
}

}  // namespace

void register_db_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_db_insert_chat_message);
    lua_setfield(L, -2, "insert_chat_message");
    lua_setglobal(L, "db");
}

}  // namespace workernode
