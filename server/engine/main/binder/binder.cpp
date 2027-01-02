#include "binder.h"

extern "C" {
#include "lua.h"
}

namespace mainnode {

namespace {
// 上下文指针存在 Lua 全局变量里（每个 lua_State 的全局表独立，互不干扰）。
const char* kCtxKey = "__engine_ctx";
}  // namespace

Context* get_context(lua_State* L) {
    lua_getglobal(L, kCtxKey);
    Context* ctx = static_cast<Context*>(lua_touserdata(L, -1));
    lua_pop(L, 1);
    return ctx;
}

void bind_all(lua_State* L, Context& ctx) {
    // 存 ctx 指针，供各模块 C 函数取用
    lua_pushlightuserdata(L, &ctx);
    lua_setglobal(L, kCtxKey);

    register_for_caller_module(L);
    register_log_module(L);
    register_user_module(L);
    register_jwt_module(L);
    register_pwd_module(L);
    register_json_module(L);
    register_rpc_module(L);
    register_chat_module(L);
    register_timer_module(L);
}

}  // namespace mainnode
