#include "binder.h"

#include "jwt_auth.h"

#include <cstdint>
#include <string>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace mainnode {

namespace {

// jwt.sign(uid, username, nickname, role) -> token
int lua_jwt_sign(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->jwt) {
        lua_pushnil(L);
        return 1;
    }
    uint32_t uid = static_cast<uint32_t>(luaL_checkinteger(L, 1));
    const char* username = luaL_checkstring(L, 2);
    const char* nickname = luaL_optstring(L, 3, "");
    const char* role = luaL_optstring(L, 4, "");
    std::string token = ctx->jwt->sign(uid, username, nickname, role);
    lua_pushstring(L, token.c_str());
    return 1;
}

// jwt.verify(token) -> ok, payload{uid,username,nickname,role}
int lua_jwt_verify(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->jwt) {
        lua_pushboolean(L, 0);
        return 1;
    }
    const char* token = luaL_checkstring(L, 1);
    common::JwtPayload payload;
    bool ok = ctx->jwt->verify(token, payload);
    lua_pushboolean(L, ok);
    if (ok) {
        lua_newtable(L);
        lua_pushinteger(L, payload.uid);
        lua_setfield(L, -2, "uid");
        lua_pushstring(L, payload.username.c_str());
        lua_setfield(L, -2, "username");
        lua_pushstring(L, payload.nickname.c_str());
        lua_setfield(L, -2, "nickname");
        lua_pushstring(L, payload.role.c_str());
        lua_setfield(L, -2, "role");
        return 2;
    }
    return 1;
}

}  // namespace

void register_jwt_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_jwt_sign);
    lua_setfield(L, -2, "sign");
    lua_pushcfunction(L, lua_jwt_verify);
    lua_setfield(L, -2, "verify");
    lua_setglobal(L, "jwt");
}

}  // namespace mainnode
