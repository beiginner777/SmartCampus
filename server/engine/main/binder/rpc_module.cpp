#include "binder.h"

#include "rpc_client.h"

#include <cstdint>
#include <string>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace mainnode {

namespace {

// rpc.callWithoutWaiting(target, method, args, callback?) -> 无返回值
//   target:   目标节点名（"worker" / "resource" 等，由 node.lua 注册）
//   method:   方法名（如 "submit_attendance"）
//   args:     参数 table（复用 json.encode 序列化）
//   callback: 可选，回包回调函数（接收 result table）；不传则 fire-and-forget
int lua_call_without_waiting(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->rpc_client || !ctx->rpc_callbacks) {
        return 0;
    }

    const char* target = luaL_checkstring(L, 1);
    const char* method = luaL_checkstring(L, 2);

    // args table（参数 3）→ JSON 字符串（复用 json.encode）
    lua_getglobal(L, "json");
    lua_getfield(L, -1, "encode");
    lua_pushvalue(L, 3);
    lua_call(L, 1, 1);
    const char* payload = lua_tostring(L, -1);
    std::string payload_str = payload ? payload : "";
    lua_pop(L, 2);  // 弹 JSON 字符串 + json 表

    uint32_t request_id = ctx->rpc_client->next_request_id();

    // callback（参数 4，可选）：luaL_ref 存 registry，回包时引擎按 request_id 调它
    if (!lua_isnoneornil(L, 4)) {
        lua_pushvalue(L, 4);
        (*ctx->rpc_callbacks)[request_id] = luaL_ref(L, LUA_REGISTRYINDEX);
    }

    ctx->rpc_client->call_without_waiting(target, method, request_id, payload_str);
    return 0;
}

}  // namespace

void register_rpc_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_call_without_waiting);
    lua_setfield(L, -2, "callWithoutWaiting");
    lua_setglobal(L, "rpc");
}

}  // namespace mainnode
