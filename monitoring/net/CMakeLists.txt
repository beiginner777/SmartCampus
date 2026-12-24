# 网络层：HTTP 登录 + TCP 长连接（鉴权/心跳/重连）
add_library(net STATIC
    authclient.cpp
    authclient.h
    gatewayclient.cpp
    gatewayclient.h
    backoff.h
    protocol.h
)

target_include_directories(net PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(net PUBLIC Qt5::Network base protocol)
