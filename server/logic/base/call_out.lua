-- call_out.lua：定时器业务层封装（CALL_OUT）+ 引擎回调入口（luaOnceCB/luaMultiCB）
-- 底层依赖引擎注册的 timer binder（timer.call_once / call_multi / remove）。
-- 回调存 mname+fname（字符串），到期时动态查 _G[mname][fname]，热更新后仍能调到新函数。
-- 注意：注册时不校验模块/函数是否存在——因为 Import 的 __init__ 先于 global.lua 的
-- 「XXX = Import(...)」赋值执行，此时 _G[XXX] 还是 nil，只能到期时再查。

CALL_OUT = {}

local function doCB(id)
    local info = CB_MGR.getCBInfo(id)
    if not info then
        return
    end
    local m = _G[info.mname]
    if not m then
        return
    end
    local f = m[info.fname]
    if not f then
        return
    end
    f(unpack(info.paramTbl))
end

-- 一次性定时器：time 秒后回调 _G[mname][fname](...)
function CALL_OUT.callOnce(mname, fname, time, ...)
    if time <= 0 then
        time = 0.1
    end
    local id = CB_MGR.fetchCallbackId(mname, fname, ...)
    timer.call_once(id, time)
    return id
end

-- 周期定时器：每 time 秒回调一次，直到 removeCallOut
function CALL_OUT.callFre(mname, fname, time, ...)
    local id = CB_MGR.fetchCallbackId(mname, fname, ...)
    timer.call_multi(id, time)
    return id
end

-- 取消定时器并清回调信息
function CALL_OUT.removeCallOut(id)
    if not id then
        return
    end
    timer.remove(id)
    CB_MGR.clearCBInfo(id)
end

-- ===== 引擎回调入口（C++ 定时线程到期时调用，id 为 CB_MGR 里的回调 id）=====
function luaOnceCB(id)
    doCB(id)
    CB_MGR.clearCBInfo(id)
end

function luaMultiCB(id)
    doCB(id)
end
