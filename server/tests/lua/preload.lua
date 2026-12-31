-- 测试脚本：验证 engine 的协议分发机制（__ProtocolMessageDispatch + for_maker + for_caller）

for_maker = {}

function __ProtocolMessageDispatch(msg_id, ...)
    local handler = for_maker[msg_id]
    if handler then
        handler(...)
    end
end

-- 测试 handler：收到 0x9999，回 for_caller.c_test_resp
for_maker[0x9999] = function(conn_id, uid, seq, body)
    for_caller.c_test_resp(conn_id, seq, '{"reply":"ok"}')
end
