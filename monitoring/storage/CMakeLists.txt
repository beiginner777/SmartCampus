# SQLite 存储封装：每线程独立连接 + WAL + 事务批量
add_library(storage STATIC
    storageworker.cpp
    storageworker.h
    sqlrepository.cpp
    sqlrepository.h
)

target_include_directories(storage PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(storage PUBLIC Qt5::Sql core)
