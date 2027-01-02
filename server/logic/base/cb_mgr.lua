-- cb_mgr.lua：定时器回调信息管理（CB_MGR）
-- 回调不以函数对象保存，而是存「模块名 mname + 函数名 fname + 参数表 paramTbl」，
-- 这样模块被热更新替换后，已有定时器仍能通过 _G[mname][fname] 找到新函数。

cbGlobalId = 0

CB_MGR = {}
CB_MGR.callBackTbl = {}

function CB_MGR.fetchCallbackId(mname, fname, ...)
    cbGlobalId = cbGlobalId + 1
    CB_MGR.callBackTbl[cbGlobalId] = {
        mname = mname,
        fname = fname,
        paramTbl = { ... },
    }
    return cbGlobalId
end

function CB_MGR.getCBInfo(id)
    return CB_MGR.callBackTbl[id]
end

function CB_MGR.clearCBInfo(id)
    CB_MGR.callBackTbl[id] = nil
end
