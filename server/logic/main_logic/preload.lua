-- main_logic/preload.lua：main 节点入口

for_maker = {}   -- 协议（msg_type 或 HTTP path）→ handler（for_caller 由引擎注册）

UPDATE_LIST_PATH = "logic/main_logic/update_list.lua"  -- 本节点热更新清单

-- 基础能力：模块化加载 + 热更新
base = {
    "logic/base/import.lua",
    "logic/base/hotfix.lua",
    "logic/base/cb_mgr.lua",
    "logic/base/call_out.lua",
    "logic/main_logic/global.lua"
}

-- TCP 测试协议 0x9999
local function on_test(conn_id, uid, seq, body)
    log.info("main 收到 uid=" .. uid .. " body=" .. body)
    for_caller.c_test_resp(conn_id, seq, '{"reply":"hello from main"}')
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

-- main节点的启动入口
function start_smart_campus()
    for _, path in ipairs(base) do
        dofile(path)   -- 失败会抛 Lua 错误，由引擎 pcall 捕获
    end
    -- demo：测试服务间 RPC（worker 需已启动），验证回包 callback 触发
    rpc.callWithoutWaiting("worker", "echo", {test = 1, hello = "world"}, function(result)
        log.info("main 收到 worker 回包: " .. json.encode(result))
    end)
end
