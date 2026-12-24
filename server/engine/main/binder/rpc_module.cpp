#include "binder.h"

#include "rpc_client.h"

#include <cstdint>
#include <string>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace mainnode {
    struct Context;

    namespace {

// rpc.send_to(conn_id, msg_type, seq, body)
int lua_send_to(lua_State* L) {
    Context* ctx = get_context(L);
    const char* conn_id = luaL_checkstring(L, 1);
    uint32_t msg_type = static_cast<uint32_t>(luaL_checkinteger(L, 2));
    uint32_t seq = static_cast<uint32_t>(luaL_checkinteger(L, 3));
    size_t len = 0;
    const char* body = luaL_checklstring(L, 4, &len);
    if (ctx && ctx->rpc) {
        ctx->rpc->send_to(conn_id, msg_type, seq, std::string(body, len));
    }
    return 0;
}

}  // namespace

void register_rpc_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_send_to);
    lua_setfield(L, -2, "send_to");
    lua_setglobal(L, "rpc");
}

}  // namespace mainnode
