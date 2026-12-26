#pragma once

#include <QWidget>

// 圆形仪表盘：270° 弧 + 刻度 + 指针 + 数值。静态背景（弧/刻度）缓存到 QPixmap，值变化只重绘指针。
class GaugeWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(double value READ value WRITE setValue)
    Q_PROPERTY(double minimum READ minimum WRITE setMinimum)
    Q_PROPERTY(double maximum READ maximum WRITE setMaximum)
public:
    explicit GaugeWidget(QWidget* parent = nullptr);

    double value() const { return value_; }
    double minimum() const { return min_; }
    double maximum() const { return max_; }

public slots:
    void setValue(double v);
    void setMinimum(double m);
    void setMaximum(double m);
    void setRange(double min, double max);

protected:
    void paintEvent(QPaintEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;

private:
    void rebuildBackground();

    double value_ = 0.0;
    double min_ = 0.0;
    double max_ = 100.0;
    QPixmap background_;
};
