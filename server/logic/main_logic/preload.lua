-- main_logic/preload.lua：main 节点入口

for_maker = {}   -- 协议（msg_type 或 HTTP path）→ handler
for_caller = {}  -- 回包封装

-- 基础能力：模块化加载 + 热更新
base = {
    "logic/base/import.lua",
    "logic/base/hotfix.lua",
    "logic/main_logic/global.lua"
}

-- TCP 测试协议 0x9999
local function on_test(conn_id, uid, seq, body)
    log.info("main 收到 uid=" .. uid .. " body=" .. body)
    for_caller.send(conn_id, 0x8999, seq, '{"reply":"hello from main"}')
end

-- 测试协议
for_maker[0x9999] = on_test

-- ===== 引擎固定回调：统一分发入口 =====
function __ProtocolMessageDispatch(msg_id, ...)
    local handler = for_maker[msg_id]
    if handler then
        return handler(...)   -- 透传返回值（HTTP 用，TCP 忽略）
    end
end

-- 回包封装
function for_caller.send(conn_id, msg_type, seq, body)
    rpc.send_to(conn_id, msg_type, seq, body)
end

-- main节点的启动入口
function start_smart_campus()
    for _, path in ipairs(base) do
        dofile(path)   -- 失败会抛 Lua 错误，由引擎 pcall 捕获
    end
end
