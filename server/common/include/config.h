#pragma once

#include <cstdint>
#include <string>

namespace common {

// JWT 配置
struct JwtCfg {
    std::string secret = "change-me";
    int expire_seconds = 7200;
};

// 心跳保活配置
struct HeartbeatCfg {
    int interval_seconds = 30;  // 客户端心跳间隔（约定）
    int timeout_seconds = 90;   // 超过该值未心跳则踢下线
};

// Auth 服务（HTTP）配置
struct AuthCfg {
    std::string host = "0.0.0.0";
    uint16_t port = 8080;
};

// 网关控制面 gRPC 配置（AuthServer 据此踢人）
struct GatewayGrpcCfg {
    std::string host = "127.0.0.1";  // 写入路由表的可连接地址
    uint16_t port = 9001;
};

// main 节点 gRPC 配置（gate 据此连接 main；main 监听地址固定 0.0.0.0）
struct MainGrpcCfg {
    std::string host = "127.0.0.1";
    uint16_t port = 9002;
};

// agent 节点 gRPC 配置（gate 据此连接 agent；agent 监听地址固定 0.0.0.0）
struct AgentGrpcCfg {
    std::string host = "127.0.0.1";
    uint16_t port = 9003;
};

// worker 节点 gRPC 配置（异步落库 + 风控；worker 监听地址固定 0.0.0.0）
struct WorkerGrpcCfg {
    std::string host = "127.0.0.1";
    uint16_t port = 9004;
};

// resource 节点 gRPC 配置（OSS 直传签发，占位；resource 监听地址固定 0.0.0.0）
struct ResourceGrpcCfg {
    std::string host = "127.0.0.1";
    uint16_t port = 9005;
};

// PostgreSQL 配置
struct PostgresCfg {
    std::string host = "127.0.0.1";
    uint16_t port = 5432;
    std::string user = "postgres";
    std::string password;
    std::string database = "smart_campus";
    int pool_size = 8;
};

// Redis 配置
struct RedisCfg {
    std::string host = "127.0.0.1";
    uint16_t port = 6380;
    std::string password;   // requirepass 时使用
    int pool_size = 8;
};

// 服务端配置：从 JSON 文件加载 (third-party/jsoncpp)
// 字段见 config/server.json
struct Config {
    // 网关监听
    std::string host = "0.0.0.0";
    uint16_t port = 9000;
    int thread_count = 4;

    // 日志
    std::string log_level = "info";
    std::string log_file = "logs/server.log";

    // 各子系统配置
    JwtCfg jwt;
    HeartbeatCfg heartbeat;
    PostgresCfg postgres;
    RedisCfg redis;
    AuthCfg auth;
    GatewayGrpcCfg gateway_grpc;
    MainGrpcCfg main_grpc;
    AgentGrpcCfg agent_grpc;
    WorkerGrpcCfg worker_grpc;
    ResourceGrpcCfg resource_grpc;

    // 从 JSON 文本解析 (供加载与单元测试复用), 失败抛 std::runtime_error
    static Config from_json(const std::string& text);

    // 从文件加载, 失败抛 std::runtime_error
    static Config load(const std::string& path);
};

}  // namespace common
