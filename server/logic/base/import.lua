-- import.lua：模块化加载（每个 lua 文件是一个模块，拥有独立环境表）

_ImportModule = _ImportModule or {}

local function doImport(PathFile)
    local func, err = loadfile(PathFile)
    if not func then
        return func, err
    end
    local New = {}
    _ImportModule[PathFile] = New
    -- 模块环境：访问不到模块自己定义的变量时，回退到 _G（引擎接口 rpc/log/user 等）
    setmetatable(New, { __index = _G })
    -- 把脚本的全局变量写进 New（模块自己的表），而不是 _G
    setfenv(func, New)()
    New.__FILE__ = PathFile
    if rawget(New, "__init__") then
        New:__init__()
    end
    return New
end

local function SafeImport(PathFile)
    local Old = _ImportModule[PathFile]
    if Old then
        return Old
    end
    return doImport(PathFile)
end

function Import(PathFile)
    local Module, Err = SafeImport(PathFile)
    assert(Module, Err)
    return Module
end
