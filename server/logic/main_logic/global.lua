
-- 基础能力
AUTO_UPDATE = Import("logic/base/auto_update.lua")
-- 业务能力
USER_LOGIN = Import("logic/main_logic/module/auth/user_login.lua")
USER_REGISTER = Import("logic/main_logic/module/auth/user_register.lua")
USER_REFRESH = Import("logic/main_logic/module/auth/user_refresh.lua")
CHAT = Import("logic/main_logic/module/chat.lua")