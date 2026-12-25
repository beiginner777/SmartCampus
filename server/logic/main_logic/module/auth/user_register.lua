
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

-- ===== 初始化：热更新时重新执行，重新注册 for_maker =====
function __init__()
    for_maker["/register"] = on_register
    log.info("main_logic module/auth/user_register.lua loaded")
end
