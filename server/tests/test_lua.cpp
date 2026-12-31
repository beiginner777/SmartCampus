#include <gtest/gtest.h>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

// A1 验收：Lua 5.1.5 编译链接成功，VM 能创建、执行脚本、正确报错。

TEST(LuaTest, CreateStateAndRunScript) {
    lua_State* L = luaL_newstate();
    ASSERT_NE(L, nullptr);
    luaL_openlibs(L);

    // 执行一段返回值的脚本，验证 Lua 计算
    ASSERT_EQ(luaL_dostring(L, "return 1 + 1"), 0);
    EXPECT_EQ(static_cast<int>(lua_tointeger(L, -1)), 2);
    lua_pop(L, 1);

    // 验证全局变量读写
    ASSERT_EQ(luaL_dostring(L, "answer = 42"), 0);
    lua_getglobal(L, "answer");
    EXPECT_EQ(static_cast<int>(lua_tointeger(L, -1)), 42);
    lua_pop(L, 1);

    lua_close(L);
}

TEST(LuaTest, ScriptErrorIsCaught) {
    lua_State* L = luaL_newstate();
    ASSERT_NE(L, nullptr);
    luaL_openlibs(L);

    // 语法错误应返回非 0（错误信息压栈，不崩溃）
    ASSERT_NE(luaL_dostring(L, "this is not valid lua !!!"), 0);
    lua_close(L);
}
