#pragma once

// 主题管理：从资源加载 QSS 应用到 qApp，记录当前主题，预留切换。
class ThemeManager {
public:
    enum class Theme { Dark, Light };

    static void apply(Theme theme);  // 加载对应 QSS 并 setStyleSheet 到 qApp
    static Theme current();

private:
    static Theme current_;
};
