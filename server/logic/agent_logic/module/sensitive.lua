-- 敏感词过滤（朴素匹配版；后续可升级 AC 自动机提升效率）

-- 敏感词库（占位，联调后替换实际词库）
local words = {"test_sensitive", "测试敏感词"}

-- check(content) -> true 含敏感词 / false 通过
function check(content)
    for _, w in ipairs(words) do
        if string.find(content, w, 1, true) then
            return true
        end
    end
    return false
end
