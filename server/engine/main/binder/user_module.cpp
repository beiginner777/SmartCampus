#include "binder.h"

#include "logger.h"
#include "pg_pool.h"

#include <string>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace mainnode {

namespace {

// user.find_by_name(username) -> record{id,password_hash,nickname,role,tags,icon} | nil | nil, err
int lua_user_find_by_name(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->pg) {
        lua_pushnil(L);
        lua_pushstring(L, "pg 未连接");
        return 2;
    }
    const char* username = luaL_checkstring(L, 1);
    try {
        auto conn = ctx->pg->acquire();
        auto res = conn.query(
            "SELECT id, password_hash, nickname, role, tags, icon FROM users WHERE username=$1",
            {username});
        if (res.rows() == 0) {
            lua_pushnil(L);
            return 1;
        }
        lua_newtable(L);
        lua_pushstring(L, res.value(0, 0));
        lua_setfield(L, -2, "id");
        lua_pushstring(L, res.value(0, 1));
        lua_setfield(L, -2, "password_hash");
        lua_pushstring(L, res.value(0, 2));
        lua_setfield(L, -2, "nickname");
        lua_pushstring(L, res.value(0, 3));
        lua_setfield(L, -2, "role");
        lua_pushstring(L, res.value(0, 4));
        lua_setfield(L, -2, "tags");
        lua_pushstring(L, res.value(0, 5));
        lua_setfield(L, -2, "icon");
        return 1;
    } catch (const std::exception& e) {
        lua_pushnil(L);
        lua_pushstring(L, e.what());
        return 2;
    }
}

// user.create(username, password_hash, role, nickname, tags) -> affected | nil, err
int lua_user_create(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->pg) {
        lua_pushnil(L);
        lua_pushstring(L, "pg 未连接");
        return 2;
    }
    const char* username = luaL_checkstring(L, 1);
    const char* password_hash = luaL_checkstring(L, 2);
    int role = static_cast<int>(luaL_checkinteger(L, 3));
    const char* nickname = luaL_optstring(L, 4, "");
    const char* tags = luaL_optstring(L, 5, "");
    try {
        auto conn = ctx->pg->acquire();
        int affected = conn.execute(
            "INSERT INTO users(username, password_hash, role, nickname, tags) VALUES($1,$2,$3,$4,$5)",
            {username, password_hash, std::to_string(role), nickname, tags});
        lua_pushinteger(L, affected);
        return 1;
    } catch (const std::exception& e) {
        lua_pushnil(L);
        lua_pushstring(L, e.what());
        return 2;
    }
}

}  // namespace

void register_user_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_user_find_by_name);
    lua_setfield(L, -2, "find_by_name");
    lua_pushcfunction(L, lua_user_create);
    lua_setfield(L, -2, "create");
    lua_setglobal(L, "user");
}

}  // namespace mainnode
