#include "binder.h"

#include "gateway_client.h"

#include <cstdint>
#include <string>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace agentnode {

namespace {

// 下行协议表：msg_type → 协议名 + 是否按 uid 广播
struct DownstreamProtocol {
    uint16_t msg_type;
    const char* name;
    bool by_uid;  // true=按 uid 广播，false=按 conn_id 单播
};

const DownstreamProtocol kDownstreamProtocols[] = {
    {0x8007, "c_position_report_resp", false},  // 上报响应（按 conn_id）
    {0x8008, "c_user_enter", true},             // 新用户进入（按 uid 广播给邻格）
    {0x8008, "c_user_enter_to", false},         // 新用户进入（按 conn_id 单播给上报者，反向）
    {0x8009, "c_user_leave", true},             // 用户离开（按 uid 广播给邻格）
    {0x8009, "c_user_leave_to", false},         // 用户离开（按 conn_id 单播给上报者，反向）
    {0x800A, "c_position_update", true},        // 位置更新（按 uid 广播）
    {0x8023, "c_broadcast_resp", false},        // 广播响应（按 conn_id）
    {0x8024, "c_broadcast_push", true},         // 广播推送（按 uid）
};

// for_caller.c_xxx：发送闭包（msg_type + by_uid 作为 upvalue 固定）
int lua_send_closure(lua_State* L) {
    uint16_t msg_type = static_cast<uint16_t>(lua_tointeger(L, lua_upvalueindex(1)));
    bool by_uid = lua_toboolean(L, lua_upvalueindex(2)) != 0;
    Context* ctx = get_context(L);
    if (!ctx || !ctx->rpc) {
        return 0;
    }
    if (by_uid) {
        // for_caller.c_xxx(uid, body)
        uint32_t uid = static_cast<uint32_t>(luaL_checkinteger(L, 1));
        size_t len = 0;
        const char* body = luaL_checklstring(L, 2, &len);
        ctx->rpc->send_to_uid(uid, msg_type, 0, std::string(body, len));
    } else {
        // for_caller.c_xxx(conn_id, seq, body)
        const char* conn_id = luaL_checkstring(L, 1);
        uint32_t seq = static_cast<uint32_t>(luaL_checkinteger(L, 2));
        size_t len = 0;
        const char* body = luaL_checklstring(L, 3, &len);
        ctx->rpc->send_to(conn_id, msg_type, seq, std::string(body, len));
    }
    return 0;
}

}  // namespace

void register_for_caller_module(lua_State* L) {
    lua_newtable(L);  // for_caller = {}
    for (const auto& p : kDownstreamProtocols) {
        lua_pushinteger(L, p.msg_type);  // upvalue 1: msg_type
        lua_pushboolean(L, p.by_uid);    // upvalue 2: by_uid
        lua_pushcclosure(L, lua_send_closure, 2);
        lua_setfield(L, -2, p.name);  // for_caller[name] = 闭包
    }
    lua_setglobal(L, "for_caller");
}

}  // namespace agentnode
