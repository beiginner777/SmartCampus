#include "binder.h"

#include "logger.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace workernode {

namespace {

// log.info(...) / log.error(...)
int lua_log_info(lua_State* L) {
    LOG_INFO("{}", luaL_checkstring(L, 1));
    return 0;
}

int lua_log_error(lua_State* L) {
    LOG_ERROR("{}", luaL_checkstring(L, 1));
    return 0;
}

}  // namespace

void register_log_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_log_info);
    lua_setfield(L, -2, "info");
    lua_pushcfunction(L, lua_log_error);
    lua_setfield(L, -2, "error");
    lua_setglobal(L, "log");
}

}  // namespace workernode
