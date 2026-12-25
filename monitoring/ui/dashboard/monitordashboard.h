#pragma once

#include <QJsonObject>
#include <QWidget>

class QTimer;
class QLabel;
class GaugeWidget;
class LevelBarWidget;
class LedWidget;
class TopologyWidget;

// 监控大屏：SCADA 组态化（仪表盘/LED/水位条/拓扑图 + 降级状态机 + AOI 网格）。
class MonitorDashboard : public QWidget {
    Q_OBJECT
public:
    explicit MonitorDashboard(QWidget* parent = nullptr);

    // 更新指标（监控数据，占位 JSON 格式，待后端对齐）
    void updateMetrics(const QJsonObject& data);

private:
    GaugeWidget* cpuGauge_ = nullptr;
    GaugeWidget* memGauge_ = nullptr;
    GaugeWidget* bwGauge_ = nullptr;
    LevelBarWidget* qpsBar_ = nullptr;
    LevelBarWidget* latencyBar_ = nullptr;
    LedWidget* level0_ = nullptr;  // 降级 Level 0/1/2
    LedWidget* level1_ = nullptr;
    LedWidget* level2_ = nullptr;
    QLabel* connLabel_ = nullptr;
    QLabel* aoiLabel_ = nullptr;
    QTimer* demoTimer_ = nullptr;  // 演示用（后端联调前模拟数据）
    double t_ = 0.0;
};
