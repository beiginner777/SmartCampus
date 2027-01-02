# main 引擎：Lua VM + gRPC(MainService) + 登录/注册/鉴权业务
add_executable(main
    main.cpp
    engine.cpp
    binder/binder.cpp
    binder/for_caller_module.cpp
    binder/log_module.cpp
    binder/user_module.cpp
    binder/jwt_module.cpp
    binder/pwd_module.cpp
    binder/json_module.cpp
    binder/rpc_module.cpp
    binder/chat_module.cpp
    binder/timer_module.cpp
    rpc/gateway_client.cpp
    rpc/main_service_impl.cpp
    rpc/internal_service_impl.cpp)

target_include_directories(main PRIVATE . rpc)

target_link_libraries(main PRIVATE
    common
    lua_static
    internal_msg_proto
    grpc_deps)
