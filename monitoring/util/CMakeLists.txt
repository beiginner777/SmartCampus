# 高频刷新工具：环形缓冲 + LTTB 降采样 + 告警同源抑制 + 配置 diff
add_library(util STATIC
    lttb/lttb.cpp
    lttb/lttb.h
    lttb/ringbuffer.h
    alarm/alarmtypes.h
    alarm/alarmsuppressor.h
    alarm/alarmsuppressor.cpp
    config/jsondiff.h
    config/jsondiff.cpp
)

target_include_directories(util PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lttb
    ${CMAKE_CURRENT_SOURCE_DIR}/alarm
    ${CMAKE_CURRENT_SOURCE_DIR}/config
)
target_link_libraries(util PUBLIC Qt5::Core)
