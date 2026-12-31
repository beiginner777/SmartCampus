#include "monitordashboard.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>

#include "gaugewidget/gaugewidget.h"
#include "ledwidget/ledwidget.h"
#include "levelbarwidget/levelbarwidget.h"
#include "topologywidget/topologywidget.h"

MonitorDashboard::MonitorDashboard(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);

    // 第一行：CPU/内存/带宽 仪表盘 + 节点状态/降级状态
    auto* topRow = new QHBoxLayout();

    cpuGauge_ = new GaugeWidget(this);
    cpuGauge_->setRange(0, 100);
    topRow->addWidget(cpuGauge_);

    memGauge_ = new GaugeWidget(this);
    memGauge_->setRange(0, 100);
    topRow->addWidget(memGauge_);

    bwGauge_ = new GaugeWidget(this);
    bwGauge_->setRange(0, 100);
    topRow->addWidget(bwGauge_);

    auto* statusCol = new QVBoxLayout();
    statusCol->addWidget(new QLabel(QStringLiteral("降级级别"), this));
    auto* levelRow = new QHBoxLayout();
    level0_ = new LedWidget(this);
    level0_->setColor(Qt::green);
    level1_ = new LedWidget(this);
    level1_->setColor(Qt::yellow);
    level2_ = new LedWidget(this);
    level2_->setColor(Qt::red);
    levelRow->addWidget(new QLabel(QStringLiteral("L0"), this));
    levelRow->addWidget(level0_);
    levelRow->addWidget(new QLabel(QStringLiteral("L1"), this));
    levelRow->addWidget(level1_);
    levelRow->addWidget(new QLabel(QStringLiteral("L2"), this));
    levelRow->addWidget(level2_);
    statusCol->addLayout(levelRow);
    connLabel_ = new QLabel(QStringLiteral("连接数: 0"), this);
    statusCol->addWidget(connLabel_);
    statusCol->addStretch();
    topRow->addLayout(statusCol);

    root->addLayout(topRow);

    // 第二行：QPS/延迟 水位条 + AOI 网格状态
    auto* midRow = new QHBoxLayout();

    qpsBar_ = new LevelBarWidget(this);
    qpsBar_->setRange(0, 5000);
    qpsBar_->setThreshold(4000);
    midRow->addWidget(new QLabel(QStringLiteral("QPS"), this));
    midRow->addWidget(qpsBar_);

    latencyBar_ = new LevelBarWidget(this);
    latencyBar_->setRange(0, 10);
    latencyBar_->setThreshold(5);
    midRow->addWidget(new QLabel(QStringLiteral("AOI延迟(ms)"), this));
    midRow->addWidget(latencyBar_);

    aoiLabel_ = new QLabel(QStringLiteral("AOI 网格: -"), this);
    midRow->addWidget(aoiLabel_);
    midRow->addStretch();

    root->addLayout(midRow);

    // 第三行：拓扑图
    auto* topo = new TopologyWidget(this);
    topo->setNodes({QStringLiteral("gate"), QStringLiteral("main"), QStringLiteral("agent"),
                    QStringLiteral("worker"), QStringLiteral("Redis"), QStringLiteral("PG")});
    topo->setEdges({{0, 1}, {0, 2}, {1, 3}, {1, 5}, {3, 4}, {2, 4}, {2, 5}});
    root->addWidget(topo, 1);

    // 演示：后端联调前用定时器模拟指标
    demoTimer_ = new QTimer(this);
    connect(demoTimer_, &QTimer::timeout, this, [this]() {
        t_ += 0.1;
        QJsonObject data;
        data.insert(QStringLiteral("connections"), int(800 + 400 * sin(t_)));
        data.insert(QStringLiteral("qps"), int(2500 + 2000 * sin(t_ * 0.7)));
        data.insert(QStringLiteral("cpu"), 50 + 40 * sin(t_));
        data.insert(QStringLiteral("memory"), 55 + 30 * sin(t_ * 0.5));
        data.insert(QStringLiteral("bandwidth"), 45 + 35 * sin(t_ * 0.8));
        data.insert(QStringLiteral("level"), int(t_ * 0.5) % 3);
        QJsonObject aoi;
        aoi.insert(QStringLiteral("split"), 3);
        aoi.insert(QStringLiteral("merged"), 1);
        aoi.insert(QStringLiteral("users"), 1200);
        aoi.insert(QStringLiteral("avg_ms"), 1.2);
        aoi.insert(QStringLiteral("p99_ms"), 3.5);
        data.insert(QStringLiteral("aoi_grid"), aoi);
        updateMetrics(data);
    });
    demoTimer_->start(200);
}

void MonitorDashboard::updateMetrics(const QJsonObject& data) {
    cpuGauge_->setValue(data.value(QStringLiteral("cpu")).toDouble());
    memGauge_->setValue(data.value(QStringLiteral("memory")).toDouble());
    bwGauge_->setValue(data.value(QStringLiteral("bandwidth")).toDouble());

    qpsBar_->setValue(data.value(QStringLiteral("qps")).toDouble());
    latencyBar_->setValue(data.value(QStringLiteral("aoi_latency_ms")).toDouble(1.0));

    const int level = data.value(QStringLiteral("level")).toInt();
    level0_->setOn(level == 0);
    level1_->setOn(level == 1);
    level2_->setOn(level == 2);

    connLabel_->setText(QStringLiteral("连接数: %1").arg(data.value(QStringLiteral("connections")).toInt()));

    const QJsonObject aoi = data.value(QStringLiteral("aoi_grid")).toObject();
    aoiLabel_->setText(QStringLiteral("AOI 网格: 切分%1 合并%2 用户%3 avg %4ms p99 %5ms")
                           .arg(aoi.value(QStringLiteral("split")).toInt())
                           .arg(aoi.value(QStringLiteral("merged")).toInt())
                           .arg(aoi.value(QStringLiteral("users")).toInt())
                           .arg(aoi.value(QStringLiteral("avg_ms")).toDouble())
                           .arg(aoi.value(QStringLiteral("p99_ms")).toDouble()));
}
