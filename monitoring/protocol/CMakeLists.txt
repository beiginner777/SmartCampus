# 协议层静态库：纯 QtCore，与 UI 解耦
add_library(protocol STATIC
    FrameCodecV1.cpp
    FrameCodecV1.h
    IProtocolCodec.h
)

# PUBLIC：链接本库的目标自动获得 protocol/ 头文件路径
target_include_directories(protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(protocol PUBLIC Qt5::Core)
