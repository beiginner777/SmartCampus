#pragma once

#include "context.h"

struct lua_State;

namespace workernode {

// 从 Lua 全局变量取 worker 节点上下文（各模块的 C 函数内部用）
Context* get_context(lua_State* L);

// 各能力模块注册：每个能力一个 Lua table（_G.log / _G.json / _G.rpc）
void register_log_module(lua_State* L);
void register_json_module(lua_State* L);
void register_rpc_module(lua_State* L);
void register_db_module(lua_State* L);
void register_timer_module(lua_State* L);

// 把所有能力模块绑定到 Lua
void bind_all(lua_State* L, Context& ctx);

}  // namespace workernode
