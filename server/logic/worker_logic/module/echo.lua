-- 测试 RPC：echo（验证服务间 RPC 链路，临时 demo，后续删除）

local function on_echo(args)
    log.info("worker 收到 echo: " .. json.encode(args))
    return {code = 0, echo = args}
end

function __init__()
    rpc_maker["echo"] = on_echo
    log.info("worker_logic module/echo.lua loaded")
end
