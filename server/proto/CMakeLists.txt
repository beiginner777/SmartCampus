# 内部通信 (Gate <-> Main/Agent)：internal_msg.proto 生成
add_library(internal_msg_proto STATIC
    internal_msg.pb.cc
    internal_msg.grpc.pb.cc)

target_include_directories(internal_msg_proto PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(internal_msg_proto PUBLIC
    grpc_deps)
