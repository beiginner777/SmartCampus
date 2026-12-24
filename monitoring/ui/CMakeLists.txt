add_executable(monitoring
    ${PROJECT_SOURCE_DIR}/main.cpp
    root/mainwindow.cpp
    root/mainwindow.h
    ${PROJECT_SOURCE_DIR}/theme/theme.qrc
)

target_include_directories(monitoring PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/root)
target_link_libraries(monitoring PRIVATE Qt5::Widgets protocol logger theme)
