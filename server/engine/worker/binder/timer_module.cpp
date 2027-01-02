#include "binder.h"

#include "timer_manager.h"

#include <cstdint>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace workernode {

namespace {

// timer.call_once(id, time)：注册一次性定时器，time 秒后回调 luaOnceCB(id)
int lua_timer_call_once(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->timer) {
        return 0;
    }
    uint64_t id = static_cast<uint64_t>(luaL_checkinteger(L, 1));
    double time = luaL_checknumber(L, 2);
    ctx->timer->call_once(id, time);
    return 0;
}

// timer.call_multi(id, time)：注册周期定时器，每 time 秒回调 luaMultiCB(id)
int lua_timer_call_multi(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->timer) {
        return 0;
    }
    uint64_t id = static_cast<uint64_t>(luaL_checkinteger(L, 1));
    double time = luaL_checknumber(L, 2);
    ctx->timer->call_multi(id, time);
    return 0;
}

// timer.remove(id)：取消定时器
int lua_timer_remove(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->timer) {
        return 0;
    }
    uint64_t id = static_cast<uint64_t>(luaL_checkinteger(L, 1));
    ctx->timer->remove(id);
    return 0;
}

}  // namespace

void register_timer_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_timer_call_once);
    lua_setfield(L, -2, "call_once");
    lua_pushcfunction(L, lua_timer_call_multi);
    lua_setfield(L, -2, "call_multi");
    lua_pushcfunction(L, lua_timer_remove);
    lua_setfield(L, -2, "remove");
    lua_setglobal(L, "timer");
}

}  // namespace workernode
