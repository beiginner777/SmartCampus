-- 测试脚本：验证 engine 的协议分发机制（__ProtocolMessageDispatch + for_maker + rpc.send_to）

for_maker = {}

function __ProtocolMessageDispatch(msg_id, ...)
    local handler = for_maker[msg_id]
    if handler then
        handler(...)
    end
end

-- 测试 handler：收到 0x9999，回 rpc.send_to
for_maker[0x9999] = function(conn_id, uid, seq, body)
    rpc.send_to(conn_id, 0x8999, seq, '{"reply":"ok"}')
end
