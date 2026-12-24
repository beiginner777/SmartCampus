# 日志模块：spdlog 引擎 + qInstallMessageHandler 桥接
add_library(logger STATIC
    logger.cpp
    logger.h
)

target_include_directories(logger PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(logger PUBLIC Qt5::Core spdlog::spdlog)
