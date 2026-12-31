-- 位置上报处理（每次上报全量统计附近人数并回 nearby，不做增量推送）

-- 判断列表里是否包含 uid=27（调试用：打印 27 附近人数）
local function has_uid_27(list)
    for _, n in ipairs(list or {}) do
        if n.uid == 27 then
            return true
        end
    end
    return false
end

local function on_position_report(conn_id, uid, seq, body)
    local req = json.decode(body)
    local lat = req.lat or 0
    local lng = req.lng or 0

    log.info("收到 uid = " .. uid .. " 的位置上报信息：" .. lat .. "," .. lng)

    local r = pos.update(uid, lat, lng)

    if r.first then
        -- 首次上报：回 nearby（全量附近列表）
        -- 调试：打印 uid=27 首次上报时的附近人数（临时联调用，验证 AOI 视野）
        if uid == 27 then
            log.info("uid=27 附近有 " .. #r.nearby .. " 个人")
        elseif has_uid_27(r.nearby) then
            log.info("有用户进入 uid=27 的格子，附近有 " .. pos.nearby_count(27) .. " 个人")
        end
        for_caller.c_position_report_resp(conn_id, seq, json.encode({code = 0, nearby = r.nearby}))
        return
    end

    -- 非首次上报：暂时先返回全量附近列表（后续再具体拆分 进入/离开 当前格子的消息）
    -- 调试：有用户移动进入 uid=27 的格子时打印附近人数（临时联调用，验证 AOI 视野）
    if has_uid_27(r.entered) then
        log.info("有用户进入 uid=27 的格子，附近有 " .. pos.nearby_count(27) .. " 个人")
    end

    local nearby = {}
    for _, n in ipairs(r.stayed or {}) do
        table.insert(nearby, n)
    end
    for _, n in ipairs(r.entered or {}) do
        table.insert(nearby, n)
    end

    for_caller.c_position_report_resp(conn_id, seq, json.encode({code = 0, nearby = nearby}))
end

-- 下线处理（gate 断开通知）：只清索引（邻格用户通过各自 nearby 感知下线，不主动推送）
local function on_user_offline(conn_id, uid, seq, body)
    pos.remove(uid)
end

function __init__()
    for_maker[0x0007] = on_position_report  -- kPositionReportReq
    for_maker[0x0010] = on_user_offline     -- kUserOffline（内部，gate 断开通知）
end
