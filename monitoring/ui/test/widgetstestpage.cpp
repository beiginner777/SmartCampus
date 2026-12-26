#include "widgetstestpage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>

#include "gaugewidget/gaugewidget.h"
#include "ledwidget/ledwidget.h"
#include "levelbarwidget/levelbarwidget.h"
#include "realtimecurve/realtimecurve.h"
#include "topologywidget/topologywidget.h"

WidgetsTestPage::WidgetsTestPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);

    // 第一行：仪表盘 + LED + 水位条
    auto* row = new QHBoxLayout();

    gauge_ = new GaugeWidget(this);
    gauge_->setRange(0, 100);
    gauge_->setValue(65);
    row->addWidget(gauge_);

    auto* ledCol = new QVBoxLayout();
    ledCol->addWidget(new QLabel(QStringLiteral("节点状态"), this));
    auto* ledOn = new LedWidget(this);
    ledOn->setOn(false);
    ledOn->setColor(Qt::green);
    auto* ledOff = new LedWidget(this);
    ledOff->setOn(false);
    ledCol->addWidget(ledOn);
    ledCol->addWidget(ledOff);
    ledCol->addStretch();
    row->addLayout(ledCol);

    bar_ = new LevelBarWidget(this);
    bar_->setRange(0, 100);
    bar_->setThreshold(80);
    bar_->setValue(90);
    row->addWidget(bar_);

    root->addLayout(row);

    // 第二行：拓扑图
    auto* topo = new TopologyWidget(this);
    topo->setNodes({QStringLiteral("gate"), QStringLiteral("main"), QStringLiteral("agent"),
                    QStringLiteral("worker"), QStringLiteral("Redis"), QStringLiteral("PG")});
    topo->setEdges({{0, 1}, {0, 2}, {1, 3}, {1, 5}, {3, 4}, {2, 4}, {2, 5}});
    root->addWidget(topo, 1);

    // 第三行：实时曲线
    curve_ = new RealTimeCurve(this);
    root->addWidget(curve_, 1);

    // 动画：仪表盘/水位条动起来，展示动态刷新
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, [this]() {
        t_ += 0.1;
        gauge_->setValue(50 + 50 * sin(t_));
        bar_->setValue(50 + 50 * sin(t_ + 1));
        curve_->appendPoint(t_, 50 + 50 * sin(t_ * 0.5));
    });
    timer_->start(50);
}
