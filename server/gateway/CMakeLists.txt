# 接入网关 (C++ Asio 引擎 + gRPC 控制面)
add_executable(gateway
    src/main.cpp
    src/tcp_server.cpp
    src/session.cpp
    src/auth_service.cpp
    src/aoi_service.cpp
    src/logic.cpp
    src/logic_worker.cpp
    src/kick_service.cpp
    src/main_client.cpp
    src/gateway_service.cpp
    src/http_server.cpp)

target_include_directories(gateway PRIVATE include)

target_link_libraries(gateway PRIVATE
    common
    boost_asio
    gateway_proto
    internal_msg_proto)
