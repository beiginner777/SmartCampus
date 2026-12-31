#pragma once

#include <cstdint>
#include <string>

namespace common {

struct JwtPayload {
    uint32_t uid = 0;      // 用户 id（M1 阶段 32 位足够）
    std::string username;
    std::string nickname;  // 昵称（M2 地图广播 USER_ENTER/nearby 展示用）
    std::string role;      // 角色（student / teacher / admin），鉴权后按角色授权用
    int64_t iat = 0;       // 签发时间 Unix 秒（过期判断 + 后续吊销黑名单用）
    int64_t exp = 0;       // 过期时间 Unix 秒，0 表示不校验
};

// JWT HS256 无状态鉴权
class JwtAuth {
public:
    // secret: HS256 密钥；expire_seconds: token 有效期（秒），sign 时自动计算 exp = now + expire_seconds
    JwtAuth(std::string secret, int expire_seconds);

    // 签发 token（header.payload.signature）；nickname/role 带默认值，向后兼容旧调用
    std::string sign(uint32_t uid, const std::string& username,
                     const std::string& nickname = "",
                     const std::string& role = "") const;

    // 校验签名与过期，成功返回 true 并填充 payload
    bool verify(const std::string& token, JwtPayload& out) const;

private:
    std::string secret_;
    int expire_seconds_ = 0;  // token 有效期（秒），sign 时 exp = now + expire_seconds_
};

}  // namespace common
