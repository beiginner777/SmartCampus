# 组态控件库：仪表盘 / LED / 水位条 / 拓扑图 / 实时曲线（自绘 + QCustomPlot）
add_library(widgets STATIC
    gaugewidget/gaugewidget.cpp
    gaugewidget/gaugewidget.h
    ledwidget/ledwidget.cpp
    ledwidget/ledwidget.h
    levelbarwidget/levelbarwidget.cpp
    levelbarwidget/levelbarwidget.h
    topologywidget/topologywidget.cpp
    topologywidget/topologywidget.h
    realtimecurve/realtimecurve.cpp
    realtimecurve/realtimecurve.h
)

target_include_directories(widgets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(widgets PUBLIC Qt5::Widgets qcustomplot util)
