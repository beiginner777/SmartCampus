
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
    for_maker["/refresh"] = on_refresh
    log.info("main_logic module/auth/user_refresh.lua loaded")
end
