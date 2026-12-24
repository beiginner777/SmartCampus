-- main_logic/init.lua：main 节点的业务脚本

for_maker = {}   -- 协议（msg_type 或 HTTP path）→ handler
for_caller = {}  -- 回包封装

-- ===== 引擎固定回调：统一分发入口 =====
function __ProtocolMessageDispatch(msg_id, ...)
    local handler = for_maker[msg_id]
    if handler then
        return handler(...)   -- 透传返回值（HTTP 用，TCP 忽略）
    end
end

-- 回包封装
function for_caller.send(conn_id, msg_type, seq, body)
    rpc.send_to(conn_id, msg_type, seq, body)
end

-- ===== 业务 handler =====

-- TCP 测试协议 0x9999
local function on_test(conn_id, uid, seq, body)
    log.info("main 收到 uid=" .. uid .. " body=" .. body)
    for_caller.send(conn_id, 0x8999, seq, '{"reply":"hello from main"}')
end

-- HTTP 注册
local function on_register(params)
    local username = params.username or ""
    local password = params.password or ""
    local role = tonumber(params.role) or 0
    local nickname = params.nickname or ""
    local tags = params.tags or ""

    if username == "" or password == "" then
        return 1, json.encode({code = 1, msg = "用户名和密码不能为空"})
    end

    local hash = pwd.hash(password)
    local affected, err = user.create(username, hash, role, nickname, tags)
    if not affected then
        if string.find(err or "", "23505") then
            return 2, json.encode({code = 2, msg = "用户名已存在"})
        end
        log.error("注册写库失败: " .. tostring(err))
        return 5, json.encode({code = 5, msg = "注册失败"})
    end
    log.info("注册成功: " .. username)
    return 0, json.encode({code = 0})
end

-- HTTP 登录
local function on_login(params)
    local username = params.username or ""
    local password = params.password or ""

    local u, err = user.find_by_name(username)
    if not u then
        if err then
            log.error("登录查询失败: " .. tostring(err))
            return 5, json.encode({code = 5, msg = "数据库错误"})
        end
        return 3, json.encode({code = 3, msg = "用户名或密码错误"})
    end

    if not pwd.verify(password, u.password_hash) then
        return 3, json.encode({code = 3, msg = "用户名或密码错误"})
    end

    local uid = tonumber(u.id)
    local token = jwt.sign(uid, username, u.nickname)
    log.info("登录成功: " .. username .. " (uid=" .. uid .. ")")
    return 0, json.encode({
        code = 0, token = token, uid = uid, username = username,
        nickname = u.nickname, role = tonumber(u.role), tags = u.tags})
end

-- HTTP 刷新
local function on_refresh(params)
    local token = params.token or ""
    local ok, payload = jwt.verify(token)
    if not ok then
        return 6, json.encode({code = 6, msg = "无效或过期的 token"})
    end
    local new_token = jwt.sign(payload.uid, payload.username, payload.nickname)
    return 0, json.encode({code = 0, token = new_token})
end

-- ===== 初始化：热更新时重新执行，重新注册 for_maker =====
function __init__()
    for_maker = {}
    for_maker[0x9999] = on_test
    for_maker["/register"] = on_register
    for_maker["/login"] = on_login
    for_maker["/refresh"] = on_refresh
    log.info("main_logic init.lua loaded")
end
