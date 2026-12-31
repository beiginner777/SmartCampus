#include "config.h"
#include "engine.h"
#include "jwt_auth.h"
#include "logger.h"
#include "pg_pool.h"
#include "redis_pool.h"
#include "gateway_client.h"

#include <csignal>
#include <cstdio>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

using common::Config;
using common::JwtAuth;
using common::Logger;
using common::PgPool;
using common::RedisPool;
using mainnode::GatewayClient;
using mainnode::Context;
using mainnode::Engine;

namespace {

Engine* g_engine = nullptr;

void signal_handler(int) {
    if (g_engine) {
        g_engine->stop();
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string cfg_path = "config/server.json";
    if (argc > 1) {
        cfg_path = argv[1];
    }

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    Config cfg;
    try {
        cfg = Config::load(cfg_path);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "加载配置文件失败: %s\n", e.what());
        return 1;
    }
    try {
        Logger::init(cfg.log_level, "logs/main.log");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "日志初始化失败: %s\n", e.what());
        return 1;
    }

    try {
        // PostgreSQL 连接池
        PgPool::Options pg_opt;
        pg_opt.host = cfg.postgres.host;
        pg_opt.port = cfg.postgres.port;
        pg_opt.user = cfg.postgres.user;
        pg_opt.password = cfg.postgres.password;
        pg_opt.database = cfg.postgres.database;
        pg_opt.pool_size = cfg.postgres.pool_size;
        PgPool pg(pg_opt);
        LOG_INFO("PostgreSQL {}", pg.is_available() ? "已连接" : "不可用");

        // Redis 连接池
        RedisPool::Options redis_opt;
        redis_opt.host = cfg.redis.host;
        redis_opt.port = cfg.redis.port;
        redis_opt.password = cfg.redis.password;
        redis_opt.pool_size = cfg.redis.pool_size;
        RedisPool redis(redis_opt);
        LOG_INFO("Redis {}", redis.is_available() ? "已连接" : "不可用");

        // JWT 签发/验签
        JwtAuth jwt(cfg.jwt.secret, cfg.jwt.expire_seconds);

        // 下行 gRPC 客户端：main 经 gate 下发消息
        std::string gate_grpc_addr =
            cfg.gateway_grpc.host + ":" + std::to_string(cfg.gateway_grpc.port);
        GatewayClient rpc(gate_grpc_addr);

        Context ctx;
        ctx.pg = &pg;
        ctx.redis = &redis;
        ctx.jwt = &jwt;
        ctx.rpc = &rpc;

        // 监听所有接口（host 字段是 gate 连接 main 的地址，见 config）
        std::string listen_addr = "0.0.0.0:" + std::to_string(cfg.main_grpc.port);
        Engine engine(listen_addr, "logic/main_logic", ctx);
        g_engine = &engine;

        std::signal(SIGINT, signal_handler);
#ifdef SIGTERM
        std::signal(SIGTERM, signal_handler);
#endif

        LOG_INFO("=== Main 节点启动 ===");
        LOG_INFO("监听 {}  脚本目录 logic/main_logic", listen_addr);
        engine.run();
    } catch (const std::exception& e) {
        LOG_ERROR("Main 节点运行异常: {}", e.what());
        return 1;
    }

    LOG_INFO("Main 节点已退出");
    return 0;
}
