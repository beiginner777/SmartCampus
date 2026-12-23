# 核心基础设施：线程统一管理类（header-only）
add_library(core INTERFACE)
target_include_directories(core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(core INTERFACE Qt5::Core)
