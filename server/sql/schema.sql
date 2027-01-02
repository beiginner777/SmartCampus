-- M1 建表脚本（PostgreSQL）
--   psql -U postgres -c "CREATE DATABASE smart_campus;"
-- 再在本库执行本脚本：
--   psql -U postgres -d smart_campus -f sql/schema.sql

CREATE TABLE IF NOT EXISTS users (
    id BIGSERIAL PRIMARY KEY,
    username VARCHAR(64) NOT NULL UNIQUE,
    password_hash VARCHAR(128) NOT NULL,      -- PBKDF2-HMAC-SHA256 存储串
    role SMALLINT NOT NULL DEFAULT 0,         -- 0=student 1=teacher 2=admin
    nickname VARCHAR(64) NOT NULL DEFAULT '',
    tags VARCHAR(255) NOT NULL DEFAULT '',
    icon VARCHAR(255) NOT NULL DEFAULT 'jerry.jpg',  -- 用户头像唯一标识符（OSS 文件名）
    created_at TIMESTAMP NOT NULL DEFAULT now()
);

-- ---------------------------------------------------------------------------
-- 即时通讯（单聊先实现，群聊预留）
-- ---------------------------------------------------------------------------

-- 会话（单聊/群聊通用）
CREATE TABLE IF NOT EXISTS chatthread (
    id BIGSERIAL PRIMARY KEY,
    type SMALLINT NOT NULL,                    -- 0=私聊 1=群聊
    created_at TIMESTAMP NOT NULL DEFAULT now()
);

-- 私聊关系：一对用户唯一一个会话
CREATE TABLE IF NOT EXISTS privatechat (
    thread_id BIGINT PRIMARY KEY REFERENCES chatthread(id),
    user1_id BIGINT NOT NULL,                  -- 较小 uid
    user2_id BIGINT NOT NULL,                  -- 较大 uid
    created_at TIMESTAMP NOT NULL DEFAULT now(),
    UNIQUE (user1_id, user2_id)
);

-- 聊天消息：message_id 用雪花 ID（main 生成，非自增）
CREATE TABLE IF NOT EXISTS chatmessage (
    message_id BIGINT PRIMARY KEY,             -- 雪花 ID
    thread_id BIGINT NOT NULL REFERENCES chatthread(id),
    sender_id BIGINT NOT NULL,
    recv_id BIGINT NOT NULL,
    content TEXT NOT NULL,
    message_type SMALLINT NOT NULL DEFAULT 0,  -- 0=文本 1=图片 2=表情 3=文件
    client_msg_id VARCHAR(64),                 -- 客户端幂等 id（NULL 则不幂等）
    status SMALLINT NOT NULL DEFAULT 0,        -- 0=未读 1=已读 2=撤回 3=发送失败
    created_at TIMESTAMP NOT NULL DEFAULT now(),
    UNIQUE (client_msg_id)
);
CREATE INDEX IF NOT EXISTS idx_chatmessage_thread ON chatmessage(thread_id, message_id);

-- 群聊（预留，本期不实现逻辑）
CREATE TABLE IF NOT EXISTS groupchat (
    thread_id BIGINT PRIMARY KEY REFERENCES chatthread(id),
    name VARCHAR(255),
    created_at TIMESTAMP NOT NULL DEFAULT now()
);

-- 群聊成员（预留）
CREATE TABLE IF NOT EXISTS groupchatmember (
    thread_id BIGINT NOT NULL REFERENCES chatthread(id),
    user_id BIGINT NOT NULL,
    role SMALLINT NOT NULL DEFAULT 0,          -- 0=普通成员 1=管理员 2=创建者
    muted_until TIMESTAMP,
    joined_at TIMESTAMP NOT NULL DEFAULT now(),
    PRIMARY KEY (thread_id, user_id)
);
