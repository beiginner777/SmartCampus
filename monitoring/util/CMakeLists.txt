# 高频刷新工具：环形缓冲 + LTTB 降采样 + 告警同源抑制
add_library(util STATIC
    lttb/lttb.cpp
    lttb/lttb.h
    lttb/ringbuffer.h
    alarm/alarmtypes.h
    alarm/alarmsuppressor.h
    alarm/alarmsuppressor.cpp
)

target_include_directories(util PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lttb
    ${CMAKE_CURRENT_SOURCE_DIR}/alarm
)
target_link_libraries(util PUBLIC Qt5::Core)
