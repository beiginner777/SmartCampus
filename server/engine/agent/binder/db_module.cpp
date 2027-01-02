#include "binder.h"

#include "pg_pool.h"
#include "redis_pool.h"

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace agentnode {

namespace {

std::string user_info_key(uint32_t uid) { return "user_info:" + std::to_string(uid); }
std::string coord_key(uint32_t uid) { return "coord:" + std::to_string(uid); }

std::pair<double, double> query_coord(common::RedisPool* redis, uint32_t uid) {
    auto s = redis->get(coord_key(uid));
    if (!s) {
        return {0.0, 0.0};
    }
    auto comma = s->find(',');
    if (comma == std::string::npos) {
        return {0.0, 0.0};
    }
    return {std::stod(s->substr(0, comma)), std::stod(s->substr(comma + 1))};
}

// db.batch_get_user_info(uids_table) -> {{uid,nickname,icon},...}
// 批量查用户信息：先查 Redis 缓存（user_info:{uid}），miss 的查数据库 users 表，查到回填缓存
int lua_db_batch_get_user_info(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->redis || !ctx->pg) {
        lua_newtable(L);
        return 1;
    }
    common::RedisPool* redis = ctx->redis;
    common::PgPool* pg = ctx->pg;

    // 1. 解析 uids 数组（参数 1）
    luaL_checktype(L, 1, LUA_TTABLE);
    std::vector<uint32_t> uids;
    lua_pushnil(L);
    while (lua_next(L, 1) != 0) {
        uint32_t uid = static_cast<uint32_t>(luaL_checkinteger(L, -1));
        uids.push_back(uid);
        lua_pop(L, 1);
    }

    // 2. 查 Redis（user_info:{uid}），miss 的收集
    std::vector<uint32_t> miss;
    std::map<uint32_t, std::pair<std::string, std::string>> result;  // uid -> {nickname, icon}
    for (uint32_t uid : uids) {
        auto info = redis->get(user_info_key(uid));
        if (info) {
            auto sep = info->find('|');
            if (sep != std::string::npos) {
                result[uid] = {info->substr(0, sep), info->substr(sep + 1)};
                continue;
            }
        }
        miss.push_back(uid);
    }

    // 3. 批量查 DB（users WHERE id IN (...）），查到回填缓存
    if (!miss.empty()) {
        std::string sql = "SELECT id, nickname, icon FROM users WHERE id IN (";
        for (size_t i = 0; i < miss.size(); ++i) {
            if (i > 0) sql += ",";
            sql += std::to_string(miss[i]);
        }
        sql += ")";
        try {
            auto conn = pg->acquire();
            auto res = conn.query(sql, {});
            for (int i = 0; i < res.rows(); ++i) {
                uint32_t uid = static_cast<uint32_t>(std::stoul(res.value(i, 0)));
                std::string nick = res.value(i, 1);
                std::string icon = res.value(i, 2);
                result[uid] = {nick, icon};
                redis->set(user_info_key(uid), nick + "|" + icon);
            }
        } catch (const std::exception&) {
            // 查 DB 失败，忽略（result 里保留 Redis 命中的）
        }
    }

    // 4. 返回 {{uid,lat,lng,nickname,icon},...}
    lua_newtable(L);
    int idx = 1;
    for (uint32_t uid : uids) {
        auto it = result.find(uid);
        if (it == result.end()) continue;
        auto [lat, lng] = query_coord(redis, uid);
        lua_newtable(L);
        lua_pushinteger(L, uid);
        lua_setfield(L, -2, "uid");
        lua_pushnumber(L, lat);
        lua_setfield(L, -2, "lat");
        lua_pushnumber(L, lng);
        lua_setfield(L, -2, "lng");
        lua_pushstring(L, it->second.first.c_str());
        lua_setfield(L, -2, "nickname");
        lua_pushstring(L, it->second.second.c_str());
        lua_setfield(L, -2, "icon");
        lua_rawseti(L, -2, idx++);
    }
    return 1;
}

}  // namespace

void register_db_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_db_batch_get_user_info);
    lua_setfield(L, -2, "batch_get_user_info");
    lua_setglobal(L, "db");
}

}  // namespace agentnode
