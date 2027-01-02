# agent 节点：Lua VM + gRPC(AgentService) + 坐标上报/AOI 业务
add_executable(agent
    main.cpp
    engine.cpp
    binder/binder.cpp
    binder/for_caller_module.cpp
    binder/log_module.cpp
    binder/pos_module.cpp
    binder/json_module.cpp
    binder/db_module.cpp
    binder/timer_module.cpp
    rpc/gateway_client.cpp)

target_include_directories(agent PRIVATE . rpc)

target_link_libraries(agent PRIVATE
    common
    lua_static
    internal_msg_proto
    grpc_deps)
