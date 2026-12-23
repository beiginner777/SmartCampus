# 基础设施基类（header-only）
add_library(base INTERFACE)
target_include_directories(base INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(base INTERFACE Qt5::Core)
