-- auto_update.lua：热更新轮询模块
-- 每秒检查 update_list.lua，若 needUpdate 为 true，逐个 updateLuaFile 并复位写回。
-- 清单路径由各节点 preload.lua 定义（每节点一份 UPDATE_LIST_PATH）。

local UPDATE_LIST_PATH = _G.UPDATE_LIST_PATH or "logic/base/update_list.lua"

local updateFileCB = nil

-- 复位 update_list.lua 并写回磁盘（避免每 tick 重复触发更新）
local function resetUpdateList()
    local f = io.open(UPDATE_LIST_PATH, "w")
    if f then
        f:write("-- update_list.lua：热更新清单（needUpdate = true 时逐个热更）\n")
        f:write("return { needUpdate = false, fileList = {} }\n")
        f:close()
    end
end

-- 定时回调：必须为全局函数（CALL_OUT 通过 _G.AUTO_UPDATE.cbtryUpdateFile 查找）
function cbtryUpdateFile()
    local ok, tbl = pcall(dofile, UPDATE_LIST_PATH)
    if not ok then
        log.error("读取 update_list 失败: " .. tostring(tbl))
        return
    end
    if not tbl or not tbl.needUpdate then
        return
    end
    local fileList = tbl.fileList or {}
    log.info("开始热更新，共 " .. tostring(#fileList) .. " 个文件")
    for _, fileName in ipairs(fileList) do
        local upd, err = updateLuaFile(fileName)
        if upd then
            log.info("热更新成功: " .. fileName)
        else
            log.error("热更新失败: " .. fileName .. " " .. tostring(err))
        end
    end
    resetUpdateList()
    log.info("热更新结束")
end

-- __init__：首次 Import 与热更新后都会执行（热更新时 removeCallOut 避免重复定时器）
function __init__()
    if updateFileCB then
        CALL_OUT.removeCallOut(updateFileCB)
        updateFileCB = nil
    end
    updateFileCB = CALL_OUT.callFre("AUTO_UPDATE", "cbtryUpdateFile", 1)
end
