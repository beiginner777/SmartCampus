#pragma once

#include <QWidget>

class QTimer;
class GaugeWidget;
class LevelBarWidget;
class RealTimeCurve;

// 组态控件测试页：展示仪表盘/LED/水位条/拓扑图效果（Phase 1 CR 用）。
class WidgetsTestPage : public QWidget {
    Q_OBJECT
public:
    explicit WidgetsTestPage(QWidget* parent = nullptr);

private:
    QTimer* timer_ = nullptr;
    GaugeWidget* gauge_ = nullptr;
    LevelBarWidget* bar_ = nullptr;
    RealTimeCurve* curve_ = nullptr;
    double t_ = 0.0;
};
