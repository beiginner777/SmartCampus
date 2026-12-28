add_executable(monitoring
    ${PROJECT_SOURCE_DIR}/main.cpp
    root/mainwindow.cpp
    root/mainwindow.h
    debugger/protocoldebugger.cpp
    debugger/protocoldebugger.h
    dashboard/monitordashboard.cpp
    dashboard/monitordashboard.h
    test/widgetstestpage.cpp
    test/widgetstestpage.h
    login/logindialog.cpp
    login/logindialog.h
    alarm/alarmtablemodel.cpp
    alarm/alarmtablemodel.h
    alarm/alarmcenter.cpp
    alarm/alarmcenter.h
    config/configformbuilder.cpp
    config/configformbuilder.h
    config/configpanel.cpp
    config/configpanel.h
    ${PROJECT_SOURCE_DIR}/theme/theme.qrc
)

target_include_directories(monitoring PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/root
    ${CMAKE_CURRENT_SOURCE_DIR}/login
    ${CMAKE_CURRENT_SOURCE_DIR}/test
    ${CMAKE_CURRENT_SOURCE_DIR}/alarm
    ${CMAKE_CURRENT_SOURCE_DIR}/config
)
target_link_libraries(monitoring PRIVATE Qt5::Widgets protocol logger theme net widgets pluginmanager storage util)
