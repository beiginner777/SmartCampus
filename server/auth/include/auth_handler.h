#pragma once

#include "gateway_grpc_client.h"
#include "jwt_auth.h"
#include "pg_pool.h"
#include "redis_pool.h"

#include <json/json.h>

namespace auth {

// AuthServer 共享状态：PG / Redis / JWT / gRPC 踢人客户端
struct AuthContext {
    common::PgPool& pg;
    common::RedisPool& redis;
    common::JwtAuth& jwt;
    GatewayGrpcClient& gateway;  // gRPC 客户端（连接池，调 Gateway 控制面）
};

// 业务处理：返回 JSON（code=0 成功，非 0 错误）
Json::Value handle_register(const Json::Value& req, AuthContext& st);
Json::Value handle_login(const Json::Value& req, AuthContext& st);
Json::Value handle_refresh(const Json::Value& req, AuthContext& st);

}  // namespace auth
