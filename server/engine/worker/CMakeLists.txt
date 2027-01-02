# worker 节点：Lua VM + gRPC(NodeService) + 异步落库/风控
add_executable(worker
    main.cpp
    engine.cpp
    binder/binder.cpp
    binder/json_module.cpp
    binder/log_module.cpp
    binder/rpc_module.cpp
    binder/db_module.cpp
    binder/timer_module.cpp
    rpc/internal_service_impl.cpp)

target_include_directories(worker PRIVATE .)

target_link_libraries(worker PRIVATE
    common
    lua_static
    internal_msg_proto
    grpc_deps)
