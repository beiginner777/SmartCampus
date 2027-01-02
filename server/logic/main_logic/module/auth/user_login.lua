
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
    local role_map = {[0] = "student", [1] = "teacher", [2] = "admin"}
    local role = role_map[tonumber(u.role) or 0] or "student"
    local token = jwt.sign(uid, username, u.nickname, role)
    log.info("登录成功: " .. username .. " (uid=" .. uid .. ")")
    return 0, json.encode({
        code = 0, token = token, uid = uid, username = username,
        nickname = u.nickname, role = tonumber(u.role), tags = u.tags, icon = u.icon})
end

-- ===== 初始化：热更新时重新执行，重新注册 for_maker =====
function __init__()
    for_maker["/login"] = on_login
    log.info("main_logic module/auth/user_login.lua loaded")
end
