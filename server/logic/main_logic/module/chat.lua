-- 即时通讯（单聊）：发消息编排 + 历史拉取
-- 发消息：找会话 → 生成雪花 id → 回 ACK → 异步落库（worker）→ 在线判断 → 转发给接收者

local function on_chat_send(conn_id, uid, seq, body)
    local req = json.decode(body)
    local to_uid = tonumber(req.to_uid) or 0
    local content = req.content or ""
    local client_msg_id = req.client_msg_id or ""
    local message_type = tonumber(req.message_type) or 0

    if to_uid == 0 or content == "" then
        for_caller.c_chat_send_resp(conn_id, seq, json.encode({code = 1, msg = "参数错误"}))
        return
    end

    -- TODO: 根据client_msg_id 做幂等

    -- 找/建会话（单聊）
    local thread_id = chat.find_or_create_thread(uid, to_uid)
    if not thread_id then
        for_caller.c_chat_send_resp(conn_id, seq, json.encode({code = 5, msg = "会话创建失败"}))
        return
    end

    -- 生成雪花 message_id（落库前拿到，满足「先 ACK 后落库」）
    local message_id = chat.gen_msg_id()

    -- 立即回 ACK
    for_caller.c_chat_send_resp(conn_id, seq, json.encode({code = 0, message_id = message_id}))

    -- 异步落库（worker），不阻塞在线链路
    rpc.callWithoutWaiting("worker", "save_chat_msg", {
        thread_id = thread_id,
        message_id = message_id,
        sender_id = uid,
        recv_id = to_uid,
        content = content,
        message_type = message_type,
        client_msg_id = client_msg_id
    })

    -- 在线判断（main 查 Redis conn:{uid}），在线则实时转发给接收者
    if chat.is_online(to_uid) then
        for_caller.c_chat_message_push(to_uid, json.encode({
            from_uid = uid,
            content = content,
            message_id = message_id,
            message_type = message_type
        }))
    end
    -- 离线则仅落库，接收者上线后靠拉历史补齐
end

local function on_chat_history(conn_id, uid, seq, body)
    local req = json.decode(body)
    local to_uid = tonumber(req.to_uid) or 0
    local before_message_id = req.before_message_id or "0"
    local limit = tonumber(req.limit) or 50

    if to_uid == 0 then
        for_caller.c_chat_history_resp(conn_id, seq, json.encode({code = 1, msg = "参数错误"}))
        return
    end

    local thread_id = chat.find_or_create_thread(uid, to_uid)
    if not thread_id then
        for_caller.c_chat_history_resp(conn_id, seq, json.encode({code = 5, msg = "会话不存在"}))
        return
    end

    local messages = chat.history(thread_id, before_message_id, limit)
    for_caller.c_chat_history_resp(conn_id, seq, json.encode({code = 0, messages = messages}))
end

function __init__()
    for_maker[0x0020] = on_chat_send      -- kChatSendReq
    for_maker[0x0022] = on_chat_history    -- kChatHistoryReq
    log.info("main_logic module/chat.lua loaded")
end
