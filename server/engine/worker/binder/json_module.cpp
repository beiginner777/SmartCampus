#include "binder.h"

#include <json/json.h>

#include <cstdint>
#include <string>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace workernode {

namespace {

// Lua value → Json::Value（递归）
Json::Value lua_to_json(lua_State* L, int idx) {
    // 转绝对索引：递归中 push/pop 会让负索引（-1）失效
    if (idx < 0 && idx > LUA_REGISTRYINDEX) {
        idx = lua_gettop(L) + idx + 1;
    }
    switch (lua_type(L, idx)) {
    case LUA_TSTRING:
        return Json::Value(lua_tostring(L, idx));
    case LUA_TNUMBER: {
        double d = lua_tonumber(L, idx);
        if (d == static_cast<double>(static_cast<int>(d))) {
            return Json::Value(static_cast<int>(d));
        }
        return Json::Value(d);
    }
    case LUA_TBOOLEAN:
        return Json::Value(lua_toboolean(L, idx) != 0);
    case LUA_TTABLE: {
        // 有 string key 视为对象，否则视为数组
        bool is_object = false;
        lua_pushnil(L);
        while (lua_next(L, idx) != 0) {
            if (lua_type(L, -2) == LUA_TSTRING) {
                is_object = true;
            }
            lua_pop(L, 1);
            if (is_object) {
                lua_pop(L, 1);  // 弹掉残留 key，恢复栈平衡
                break;
            }
        }
        if (is_object) {
            Json::Value obj(Json::objectValue);
            lua_pushnil(L);
            while (lua_next(L, idx) != 0) {
                const char* k = lua_tostring(L, -2);
                obj[k] = lua_to_json(L, -1);
                lua_pop(L, 1);
            }
            return obj;
        }
        Json::Value arr(Json::arrayValue);
        lua_pushnil(L);
        while (lua_next(L, idx) != 0) {
            arr.append(lua_to_json(L, -1));
            lua_pop(L, 1);
        }
        return arr;
    }
    case LUA_TNIL:
    default:
        return Json::Value(Json::nullValue);
    }
}

// Json::Value → Lua value（压栈）
void json_to_lua(lua_State* L, const Json::Value& v) {
    switch (v.type()) {
    case Json::nullValue:
        lua_pushnil(L);
        break;
    case Json::intValue:
        lua_pushnumber(L, v.asInt());
        break;
    case Json::uintValue:
        lua_pushnumber(L, v.asUInt());
        break;
    case Json::realValue:
        lua_pushnumber(L, v.asDouble());
        break;
    case Json::stringValue:
        lua_pushstring(L, v.asCString());
        break;
    case Json::booleanValue:
        lua_pushboolean(L, v.asBool());
        break;
    case Json::arrayValue: {
        lua_newtable(L);
        int i = 1;
        for (const auto& e : v) {
            json_to_lua(L, e);
            lua_rawseti(L, -2, i++);
        }
        break;
    }
    case Json::objectValue: {
        lua_newtable(L);
        for (const auto& key : v.getMemberNames()) {
            json_to_lua(L, v[key]);
            lua_setfield(L, -2, key.c_str());
        }
        break;
    }
    default:
        lua_pushnil(L);
        break;
    }
}

// json.encode(table) -> string
int lua_json_encode(lua_State* L) {
    Json::Value v = lua_to_json(L, 1);
    Json::FastWriter w;
    std::string s = w.write(v);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) {
        s.pop_back();
    }
    lua_pushstring(L, s.c_str());
    return 1;
}

// json.decode(string) -> table
int lua_json_decode(lua_State* L) {
    const char* s = luaL_checkstring(L, 1);
    Json::Value root;
    Json::Reader reader;
    if (!reader.parse(s, root)) {
        lua_pushnil(L);
        return 1;
    }
    json_to_lua(L, root);
    return 1;
}

}  // namespace

void register_json_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_json_encode);
    lua_setfield(L, -2, "encode");
    lua_pushcfunction(L, lua_json_decode);
    lua_setfield(L, -2, "decode");
    lua_setglobal(L, "json");
}

}  // namespace workernode
