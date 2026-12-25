-- hotfix.lua：热更新 API（类表身份保持 + __init__ 重新执行）

-- 获取模块里 __IsClass == true 的类表
local function getClassTbl(module)
    local classTbl = {}
    for k, v in pairs(module) do
        if type(v) == "table" and rawget(v, "__IsClass") then
            classTbl[k] = v
        end
    end
    return classTbl
end

-- 递归刷新子类：只覆盖子类自己没定义或没改写的方法，保留子类 override
local function refreshSubClassFunc(oldClassIml, oldClassFunc, depth)
    local subClasses = rawget(oldClassIml, "__SubClass")
    if not subClasses then
        return
    end
    for _, subClass in pairs(subClasses) do
        for k, v in pairs(oldClassFunc) do
            if not subClass[k] or (subClass[k] == oldClassFunc[k]) then
                subClass[k] = v
            end
        end
        refreshSubClassFunc(subClass, oldClassFunc, depth + 1)
    end
end

-- 核心：把新文件内容更新到已导入的旧模块 Old 里
local function doUpdateFileByFunc(PathFile, func, Old)
    -- 第 1 步：保存旧类表和模块非函数数据
    local oldClassTbl = getClassTbl(Old)
    local oldModuleData = {}
    for k, v in pairs(Old) do
        if type(v) ~= "function" then
            if type(v) == "table" then
                if not rawget(v, "__IsClass") then
                    oldModuleData[k] = v
                end
            else
                oldModuleData[k] = v
            end
        end
    end

    -- 第 2 步：在旧模块环境执行新文件（新函数/类/变量写进 Old）
    setfenv(func, Old)()

    -- 第 3 步：保持类表身份并替换函数
    local newClassTbl = getClassTbl(Old)
    for newClassName, newClassIml in pairs(newClassTbl) do
        local oldClassIml = oldClassTbl[newClassName]
        if oldClassIml then
            local oldClassFunc = {}
            newClassTbl[newClassName] = oldClassIml
            for k, v in pairs(oldClassIml) do
                if type(v) == "function" then
                    oldClassIml[k] = nil
                    oldClassFunc[k] = v
                end
            end
            for k, v in pairs(newClassIml) do
                if type(v) == "function" then
                    oldClassIml[k] = v
                end
            end
            if oldClassIml.__SubClass then
                refreshSubClassFunc(oldClassIml, oldClassFunc, 0)
            end
        end
    end
    for k, v in pairs(newClassTbl) do
        Old[k] = v
    end

    -- 第 4 步：恢复模块非函数数据（保留运行时状态）
    for k, v in pairs(oldModuleData) do
        Old[k] = v
    end

    -- 第 5 步：重新执行 __init__（重新注册 for_maker）和 afterInitModule
    if rawget(Old, "__init__") then
        Old:__init__()
    end
    if rawget(Old, "afterInitModule") then
        Old:afterInitModule()
    end
end

-- 底层：更新某个已导入的模块
local function __updateImport(importModule, PathFile, loadfile)
    local Old = importModule[PathFile]
    if not Old then
        return false, "module not imported: " .. tostring(PathFile)
    end
    local func, err = loadfile(PathFile)
    if not func then
        return false, err
    end
    doUpdateFileByFunc(PathFile, func, Old)
    return true
end

-- 更新某个已导入的模块文件
function updateImport(PathFile)
    return __updateImport(_ImportModule, PathFile, loadfile)
end

-- 更新文件入口（fileName 即模块路径）
function updateLuaFile(fileName)
    return updateImport(fileName)
end
