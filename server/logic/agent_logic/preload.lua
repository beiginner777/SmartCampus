-- agent_logic/preload.lua：agent 节点入口

for_maker = {}   -- 协议（msg_type）→ handler（for_caller 由引擎注册）

UPDATE_LIST_PATH = "logic/agent_logic/update_list.lua"  -- 本节点热更新清单

base = {
    "logic/base/import.lua",
    "logic/base/hotfix.lua",
    "logic/base/cb_mgr.lua",
    "logic/base/call_out.lua",
    "logic/agent_logic/global.lua"
}

-- 引擎固定回调：统一分发入口
function __ProtocolMessageDispatch(msg_id, ...)
    local handler = for_maker[msg_id]
    if handler then
        return handler(...)
    end
end

-- agent 节点的启动入口
function start_smart_campus()
    for _, path in ipairs(base) do
        dofile(path)
    end
end
