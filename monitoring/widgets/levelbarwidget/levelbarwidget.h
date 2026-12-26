#pragma once

#include <QWidget>

// 带阈值水位条：垂直条，填充到 value，超 threshold 变色，黄色线标记阈值。
class LevelBarWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(double value READ value WRITE setValue)
    Q_PROPERTY(double threshold READ threshold WRITE setThreshold)
    Q_PROPERTY(double minimum READ minimum WRITE setMinimum)
    Q_PROPERTY(double maximum READ maximum WRITE setMaximum)
public:
    explicit LevelBarWidget(QWidget* parent = nullptr);

    double value() const { return value_; }
    double threshold() const { return threshold_; }
    double minimum() const { return min_; }
    double maximum() const { return max_; }

public slots:
    void setValue(double v);
    void setThreshold(double t);
    void setMinimum(double m);
    void setMaximum(double m);
    void setRange(double min, double max);

protected:
    void paintEvent(QPaintEvent* e) override;

private:
    double value_ = 0.0;
    double threshold_ = 80.0;
    double min_ = 0.0;
    double max_ = 100.0;
};
