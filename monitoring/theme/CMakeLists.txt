# 主题管理：加载 QSS 资源并应用到 qApp
add_library(theme STATIC
    thememanager.cpp
    thememanager.h
)

target_include_directories(theme PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(theme PUBLIC Qt5::Widgets)
