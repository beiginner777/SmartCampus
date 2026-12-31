cmake_minimum_required(VERSION 3.5)

project(monitoring LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt5 COMPONENTS Widgets Sql Network PrintSupport Test REQUIRED)

# spdlog（header-only，vendored 在 third_party/spdlog）
add_library(spdlog INTERFACE)
target_include_directories(spdlog INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/spdlog/include)
add_library(spdlog::spdlog ALIAS spdlog)

# QCustomPlot（单 .h + .cpp，vendored 在 third_party/qcustomplot）
add_library(qcustomplot STATIC
    third_party/qcustomplot/qcustomplot.cpp
    third_party/qcustomplot/qcustomplot.h
)
target_include_directories(qcustomplot PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/qcustomplot)
target_link_libraries(qcustomplot PUBLIC Qt5::Widgets Qt5::PrintSupport)

enable_testing()

add_subdirectory(protocol)
add_subdirectory(logger)
add_subdirectory(base)
add_subdirectory(net)
add_subdirectory(storage)
add_subdirectory(util)
add_subdirectory(widgets)
add_subdirectory(ui)
add_subdirectory(theme)
add_subdirectory(plugins)
add_subdirectory(tests)
