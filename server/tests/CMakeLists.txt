add_executable(test_config test_config.cpp)
target_link_libraries(test_config PRIVATE common gtest_main)
add_test(NAME config COMMAND test_config)

add_executable(test_codec test_codec.cpp)
target_link_libraries(test_codec PRIVATE common gtest_main)
add_test(NAME codec COMMAND test_codec)

add_executable(test_jwt test_jwt.cpp)
target_link_libraries(test_jwt PRIVATE common gtest_main)
add_test(NAME jwt COMMAND test_jwt)

add_executable(test_lua test_lua.cpp)
target_link_libraries(test_lua PRIVATE lua_static gtest_main)
add_test(NAME lua COMMAND test_lua)

add_executable(test_engine
    test_engine.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/engine.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/binder/binder.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/binder/for_caller_module.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/binder/log_module.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/binder/user_module.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/binder/jwt_module.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/binder/pwd_module.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/binder/json_module.cpp
    ${CMAKE_SOURCE_DIR}/engine/main/rpc/gateway_client.cpp)
target_include_directories(test_engine PRIVATE
    ${CMAKE_SOURCE_DIR}/engine/main
    ${CMAKE_SOURCE_DIR}/engine/main/binder
    ${CMAKE_SOURCE_DIR}/engine/main/rpc)
target_compile_definitions(test_engine PRIVATE
    ENGINE_TEST_SCRIPT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/lua")
target_link_libraries(test_engine PRIVATE common lua_static internal_msg_proto grpc_deps gtest_main)
add_test(NAME engine COMMAND test_engine)
