-- 位置上报处理：回 code/message + nearby（格子里用户信息）；按进入/离开/移动推送增量

local function on_position_report(conn_id, uid, seq, body)
    local req = json.decode(body)
    local lat = req.lat or 0
    local lng = req.lng or 0

    log.info("收到 uid = " .. uid .. " 的位置上报信息：" .. lat .. "," .. lng)

    local r = pos.update(uid, lat, lng)

    if r.first then
        -- 首次上报：回 nearby（格子里用户信息 uid+lat+lng+nickname+icon）+ 推 USER_ENTER
        local nearby_uids = {}
        for _, n in ipairs(r.nearby) do
            table.insert(nearby_uids, n.uid)
        end
        local nearby = db.batch_get_user_info(nearby_uids)
        local self_info = db.batch_get_user_info({uid})
        local nickname = self_info[1] and self_info[1].nickname or ""
        local icon = self_info[1] and self_info[1].icon or ""
        for_caller.c_position_report_resp(conn_id, seq, json.encode({code = 0, message = "ok", nearby = nearby}))

        local enter_body = json.encode({uid = uid, lat = lat, lng = lng, nickname = nickname, icon = icon})
        for _, n in ipairs(r.nearby) do
            for_caller.c_user_enter(n.uid, enter_body)
        end
        return
    end

    -- 移动：按 entered/left/stayed 增量推送
    -- 1. 离开旧格子：kUserLeave（{uid}）给 left 用户
    local leave_body = json.encode({uid = uid})
    for _, n in ipairs(r.left or {}) do
        for_caller.c_user_leave(n.uid, leave_body)
    end

    -- 2. 进入新格子：USER_ENTER 给 entered 用户 + 回 nearby（新格子里用户信息）
    local nearby = nil
    if #(r.entered or {}) > 0 then
        local self_info = db.batch_get_user_info({uid})
        local nickname = self_info[1] and self_info[1].nickname or ""
        local icon = self_info[1] and self_info[1].icon or ""
        local enter_body = json.encode({uid = uid, lat = lat, lng = lng, nickname = nickname, icon = icon})
        for _, n in ipairs(r.entered or {}) do
            for_caller.c_user_enter(n.uid, enter_body)
        end
        local new_uids = {}
        for _, n in ipairs(r.entered or {}) do table.insert(new_uids, n.uid) end
        for _, n in ipairs(r.stayed or {}) do table.insert(new_uids, n.uid) end
        nearby = db.batch_get_user_info(new_uids)
    end

    -- 3. 位置更新：kPositionUpdate（{uid,lat,lng}）给 stayed 用户
    local update_body = json.encode({uid = uid, lat = lat, lng = lng})
    for _, n in ipairs(r.stayed or {}) do
        for_caller.c_position_update(n.uid, update_body)
    end

    -- 回 POSITION_REPORT_RESP（进入新格子时含 nearby，否则只 code/message）
    if nearby then
        for_caller.c_position_report_resp(conn_id, seq, json.encode({code = 0, message = "ok", nearby = nearby}))
    else
        for_caller.c_position_report_resp(conn_id, seq, json.encode({code = 0, message = "ok"}))
    end
end

-- 下线处理（gate 断开通知）：只清索引
local function on_user_offline(conn_id, uid, seq, body)
      local neighbors = pos.remove(uid)
      local leave_body = json.encode({uid = uid})
      for _, n in ipairs(neighbors) do
          for_caller.c_user_leave(n.uid, leave_body)
      end
  end

function __init__()
    for_maker[0x0007] = on_position_report  -- kPositionReportReq
    for_maker[0x0010] = on_user_offline     -- kUserOffline（内部，gate 断开通知）
end
