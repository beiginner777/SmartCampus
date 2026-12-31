#include "binder.h"

#include "gateway_client.h"

#include <cstdint>
#include <string>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace mainnode {

namespace {

// 下行协议表：msg_type → 协议名（每个协议一个发送闭包，msg_type 固定）
struct DownstreamProtocol {
    uint16_t msg_type;
    const char* name;
};

const DownstreamProtocol kDownstreamProtocols[] = {
    {0x8999, "c_test_resp"},
    // 后续 M3 考勤等下行响应在这里加
};

// for_caller.c_xxx(conn_id, seq, body)：发送闭包（msg_type 作为 upvalue 固定）
int lua_send_closure(lua_State* L) {
    uint16_t msg_type = static_cast<uint16_t>(lua_tointeger(L, lua_upvalueindex(1)));
    Context* ctx = get_context(L);
    const char* conn_id = luaL_checkstring(L, 1);
    uint32_t seq = static_cast<uint32_t>(luaL_checkinteger(L, 2));
    size_t len = 0;
    const char* body = luaL_checklstring(L, 3, &len);
    if (ctx && ctx->rpc) {
        ctx->rpc->send_to(conn_id, msg_type, seq, std::string(body, len));
    }
    return 0;
}

}  // namespace

void register_for_caller_module(lua_State* L) {
    lua_newtable(L);  // for_caller = {}
    for (const auto& p : kDownstreamProtocols) {
        lua_pushinteger(L, p.msg_type);  // upvalue: msg_type
        lua_pushcclosure(L, lua_send_closure, 1);
        lua_setfield(L, -2, p.name);  // for_caller[name] = 闭包
    }
    lua_setglobal(L, "for_caller");
}

}  // namespace mainnode
