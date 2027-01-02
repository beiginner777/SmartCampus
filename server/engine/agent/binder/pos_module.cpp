#include "binder.h"

#include "geo_utils.h"
#include "redis_pool.h"

#include <cstdint>
#include <set>
#include <string>
#include <utility>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace agentnode {

namespace {

std::string coord_key(uint32_t uid) { return "coord:" + std::to_string(uid); }
std::string cell_key(int64_t key) { return "cell:" + std::to_string(key); }
std::string uid_cell_key(uint32_t uid) { return "uid_cell:" + std::to_string(uid); }

// 查邻域（25 格）的 uid 集合（不含 exclude）
std::set<uint32_t> query_neighbor_uids(common::RedisPool* redis, int64_t center,
                                       uint32_t exclude) {
    std::set<uint32_t> uids;
    auto xy = common::grid_xy(center);
    for (int64_t dx = -2; dx <= 2; ++dx) {
        for (int64_t dy = -2; dy <= 2; ++dy) {
            int64_t key = common::grid_key_from_xy(xy.first + dx, xy.second + dy);
            for (auto& m : redis->smembers(cell_key(key))) {
                uint32_t uid = static_cast<uint32_t>(std::stoul(m));
                if (uid != exclude) {
                    uids.insert(uid);
                }
            }
        }
    }
    return uids;
}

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

// 压栈一个 {{uid,lat,lng},...} 的 Lua table
void push_uids(lua_State* L, common::RedisPool* redis, const std::set<uint32_t>& uids) {
    lua_newtable(L);
    int i = 1;
    for (uint32_t uid : uids) {
        auto [lat, lng] = query_coord(redis, uid);
        lua_newtable(L);
        lua_pushinteger(L, uid);
        lua_setfield(L, -2, "uid");
        lua_pushnumber(L, lat);
        lua_setfield(L, -2, "lat");
        lua_pushnumber(L, lng);
        lua_setfield(L, -2, "lng");
        lua_rawseti(L, -2, i++);
    }
}

// pos.update(uid, lat, lng) -> result
// result: { first, nearby / entered / left / stayed }
int lua_pos_update(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->redis) {
        lua_pushnil(L);
        return 1;
    }
    uint32_t uid = static_cast<uint32_t>(luaL_checkinteger(L, 1));
    double lat = luaL_checknumber(L, 2);
    double lng = luaL_checknumber(L, 3);
    common::RedisPool* redis = ctx->redis;

    int64_t new_key = common::grid_key(lat, lng);
    auto old_key_str = redis->get(uid_cell_key(uid));

    lua_newtable(L);  // result

    if (!old_key_str) {
        // 首次上报
        auto nearby = query_neighbor_uids(redis, new_key, uid);
        redis->sadd(cell_key(new_key), std::to_string(uid));
        redis->set(uid_cell_key(uid), std::to_string(new_key));
        redis->set(coord_key(uid), std::to_string(lat) + "," + std::to_string(lng));

        lua_pushboolean(L, 1);
        lua_setfield(L, -2, "first");
        push_uids(L, redis, nearby);
        lua_setfield(L, -2, "nearby");
        return 1;
    }

    int64_t old_key = std::stoll(*old_key_str);
    if (old_key == new_key) {
        // 同格移动
        auto stayed = query_neighbor_uids(redis, new_key, uid);
        redis->set(coord_key(uid), std::to_string(lat) + "," + std::to_string(lng));

        lua_pushboolean(L, 0);
        lua_setfield(L, -2, "first");
        push_uids(L, redis, stayed);
        lua_setfield(L, -2, "stayed");
        return 1;
    }

    // 跨格移动
    auto old_nb = query_neighbor_uids(redis, old_key, uid);
    auto new_nb = query_neighbor_uids(redis, new_key, uid);

    std::set<uint32_t> entered, left, stayed;
    for (uint32_t u : new_nb) {
        if (old_nb.count(u)) {
            stayed.insert(u);
        } else {
            entered.insert(u);
        }
    }
    for (uint32_t u : old_nb) {
        if (!new_nb.count(u)) {
            left.insert(u);
        }
    }

    redis->srem(cell_key(old_key), std::to_string(uid));
    redis->sadd(cell_key(new_key), std::to_string(uid));
    redis->set(uid_cell_key(uid), std::to_string(new_key));
    redis->set(coord_key(uid), std::to_string(lat) + "," + std::to_string(lng));

    lua_pushboolean(L, 0);
    lua_setfield(L, -2, "first");
    push_uids(L, redis, entered);
    lua_setfield(L, -2, "entered");
    push_uids(L, redis, left);
    lua_setfield(L, -2, "left");
    push_uids(L, redis, stayed);
    lua_setfield(L, -2, "stayed");
    return 1;
}

// pos.remove(uid) -> {{uid,lat,lng},...}
int lua_pos_remove(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->redis) {
        lua_pushnil(L);
        return 1;
    }
    uint32_t uid = static_cast<uint32_t>(luaL_checkinteger(L, 1));
    common::RedisPool* redis = ctx->redis;

    auto old_key_str = redis->get(uid_cell_key(uid));
    if (!old_key_str) {
        lua_newtable(L);
        return 1;
    }
    int64_t old_key = std::stoll(*old_key_str);
    auto neighbors = query_neighbor_uids(redis, old_key, uid);

    redis->srem(cell_key(old_key), std::to_string(uid));
    redis->del(uid_cell_key(uid));
    redis->del(coord_key(uid));

    push_uids(L, redis, neighbors);
    return 1;
}

// pos.nearby_count(uid) -> 邻域用户数（只查询，不改变索引）
int lua_pos_nearby_count(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->redis) {
        lua_pushinteger(L, 0);
        return 1;
    }
    uint32_t uid = static_cast<uint32_t>(luaL_checkinteger(L, 1));
    common::RedisPool* redis = ctx->redis;

    auto cell_str = redis->get(uid_cell_key(uid));
    if (!cell_str) {
        lua_pushinteger(L, 0);
        return 1;
    }
    int64_t cell = std::stoll(*cell_str);
    auto neighbors = query_neighbor_uids(redis, cell, uid);
    lua_pushinteger(L, static_cast<lua_Integer>(neighbors.size()));
    return 1;
}

// pos.nearby_users(uid) -> {{uid,lat,lng},...}（只查询，不改变索引）
int lua_pos_nearby_users(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->redis) {
        lua_newtable(L);
        return 1;
    }
    uint32_t uid = static_cast<uint32_t>(luaL_checkinteger(L, 1));
    common::RedisPool* redis = ctx->redis;

    auto cell_str = redis->get(uid_cell_key(uid));
    if (!cell_str) {
        lua_newtable(L);
        return 1;
    }
    int64_t cell = std::stoll(*cell_str);
    auto neighbors = query_neighbor_uids(redis, cell, uid);
    push_uids(L, redis, neighbors);
    return 1;
}

// pos.nearby_users_by_coord(lat, lng, exclude_uid) -> {{uid,lat,lng},...}（按坐标查附近，只查询）
int lua_pos_nearby_users_by_coord(lua_State* L) {
    Context* ctx = get_context(L);
    if (!ctx || !ctx->redis) {
        lua_newtable(L);
        return 1;
    }
    double lat = luaL_checknumber(L, 1);
    double lng = luaL_checknumber(L, 2);
    uint32_t exclude = static_cast<uint32_t>(luaL_optinteger(L, 3, 0));
    common::RedisPool* redis = ctx->redis;

    int64_t center = common::grid_key(lat, lng);
    auto neighbors = query_neighbor_uids(redis, center, exclude);
    push_uids(L, redis, neighbors);
    return 1;
}

}  // namespace

void register_pos_module(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, lua_pos_update);
    lua_setfield(L, -2, "update");
    lua_pushcfunction(L, lua_pos_remove);
    lua_setfield(L, -2, "remove");
    lua_pushcfunction(L, lua_pos_nearby_count);
    lua_setfield(L, -2, "nearby_count");
    lua_pushcfunction(L, lua_pos_nearby_users);
    lua_setfield(L, -2, "nearby_users");
    lua_pushcfunction(L, lua_pos_nearby_users_by_coord);
    lua_setfield(L, -2, "nearby_users_by_coord");
    lua_setglobal(L, "pos");
}

}  // namespace agentnode
