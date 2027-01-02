-- 附近广播（不落库，纯实时）：btype 分支 → 敏感词过滤 → 按坐标查附近 → 分发推送

local function on_broadcast(conn_id, uid, seq, body)
    local req = json.decode(body)
    local client_bc_id = req.client_bc_id or ""
    local content = req.content or ""
    local tags = req.tags or {}
    local lng = tonumber(req.lng) or 0
    local lat = tonumber(req.lat) or 0
    local btype = tonumber(req.btype) or 0

    if content == "" then
        for_caller.c_broadcast_resp(conn_id, seq, json.encode({code = 1, msg = "参数错误", client_bc_id = client_bc_id}))
        return
    end

    -- btype 分支：1=区域广播（暂未实现，拒绝）
    if btype == 1 then
        for_caller.c_broadcast_resp(conn_id, seq, json.encode({code = 3, msg = "区域广播暂未实现", client_bc_id = client_bc_id}))
        return
    end

    -- 敏感词过滤：命中直接拒绝，不广播
    if SENSITIVE.check(content) then
        for_caller.c_broadcast_resp(conn_id, seq, json.encode({code = 2, msg = "含敏感词", client_bc_id = client_bc_id}))
        log.info("在 " .. content .. " 发现敏感词")
        -- TODO: 后续和区域广播一起落库审计
        return
    end

    -- 服务端权威时间戳
    local ts = os.time()

    -- 按坐标查附近 + 遍历推送（tags/lng/lat/btype 纯透传）
    local push_body = json.encode({
        from_uid = uid, content = content, tags = tags,
        lng = lng, lat = lat, btype = btype, ts = ts
    })
    for _, n in ipairs(pos.nearby_users_by_coord(lat, lng, uid)) do
        for_caller.c_broadcast_push(n.uid, push_body)
    end

    -- 回 ACK
    for_caller.c_broadcast_resp(conn_id, seq, json.encode({
        code = 0, client_bc_id = client_bc_id, ts = ts
    }))
end

function __init__()
    for_maker[0x0023] = on_broadcast   -- kBroadcastReq
    log.info("agent_logic module/broadcast.lua loaded")
end
