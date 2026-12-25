# 高频刷新工具：环形缓冲 + LTTB 降采样
add_library(util STATIC
    lttb/lttb.cpp
    lttb/lttb.h
    lttb/ringbuffer.h
)

target_include_directories(util PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/lttb)
target_link_libraries(util PUBLIC Qt5::Core)
