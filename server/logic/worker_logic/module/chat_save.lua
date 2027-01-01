-- 聊天消息落库（worker 侧，main 下发 save_chat_msg）

local function on_save_chat_msg(args)
    local ok = db.insert_chat_message(
        args.message_id,
        tonumber(args.thread_id),
        tonumber(args.sender_id),
        tonumber(args.recv_id),
        args.content,
        tonumber(args.message_type) or 0,
        args.client_msg_id or "",
        tonumber(args.created_at) or 0
    )
    if ok then
        return {code = 0}
    end
    return {code = 5, msg = "落库失败"}
end

function __init__()
    rpc_maker["save_chat_msg"] = on_save_chat_msg
    log.info("worker_logic module/chat_save.lua loaded")
end
