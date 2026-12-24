#include "binder.h"

#include "password.h"

#include <string>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace mainnode {

namespace {

// pwd.hash(plain) -> hash
int lua_pwd_hash(lua_State* L) {
    const char* plain = luaL_checkstring(L, 1);
    std::string hash = common::hash_password(plain);
    lua_pushstring(L, hash.c_str());
    return 1;
}

// pwd.verify(plain, stored) -> bool
int lua_pwd_verify(lua_State* L) {
    const char* plain = luaL_checkstring(L, 1);
    const char* stored = luaL_checkstring(L, 2);
    lua_pushboolean(L, common::verify_password(plain, stored));
    return 1;
}

}  // namespace

void register_pwd_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_pwd_hash);
    lua_setfield(L, -2, "hash");
    lua_pushcfunction(L, lua_pwd_verify);
    lua_setfield(L, -2, "verify");
    lua_setglobal(L, "pwd");
}

}  // namespace mainnode
