-- worker_logic/preload.lua：worker 节点入口

rpc_maker = {}   -- method → handler（服务间 RPC 分发，业务模块 __init__ 里注册）

UPDATE_LIST_PATH = "logic/worker_logic/update_list.lua"  -- 本节点热更新清单

base = {
    "logic/base/import.lua",
    "logic/base/hotfix.lua",
    "logic/base/cb_mgr.lua",
    "logic/base/call_out.lua",
    "logic/worker_logic/global.lua"
}

-- 服务间 RPC 请求的统一入口（引擎回调）：按 method 分发到 rpc_maker
function onNetData(method, request_id, payload)
    local handler = rpc_maker[method]
    if handler then
        local args = json.decode(payload)
        local result = handler(args)
        return result and json.encode(result) or ""
    end
    return ""
end

-- worker 节点的启动入口
function start_smart_campus()
    for _, path in ipairs(base) do
        dofile(path)
    end
end
