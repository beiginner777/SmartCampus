# 示例插件：NDJSON 行协议，编译成共享库，运行时由 QPluginLoader 动态加载
add_library(linejson SHARED
    linejsoncodec.cpp
    linejsoncodec.h
)

target_include_directories(linejson PRIVATE ${PROJECT_SOURCE_DIR}/protocol)
target_link_libraries(linejson PRIVATE Qt5::Core protocol)

# 输出到 build/plugins/，供运行时扫描
set_target_properties(linejson PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins
)
