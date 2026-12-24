# 插件管理器（静态库，链接进主程序）
add_library(pluginmanager STATIC
    pluginmanager.cpp
    pluginmanager.h
)
target_include_directories(pluginmanager PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pluginmanager PUBLIC Qt5::Core protocol)

# 示例插件（共享库，运行时加载）
add_subdirectory(linejson)
