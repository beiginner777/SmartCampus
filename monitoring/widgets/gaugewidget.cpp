#include "gaugewidget.h"

#include <QPainter>
#include <QResizeEvent>
#include <QtMath>

GaugeWidget::GaugeWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(120, 120);
}

void GaugeWidget::setValue(double v) {
    v = qBound(min_, v, max_);
    if (qFuzzyCompare(v, value_)) {
        return;
    }
    value_ = v;
    update();  // 只重绘指针/数值，背景已在 QPixmap 缓存
}

void GaugeWidget::setMinimum(double m) { setRange(m, max_); }
void GaugeWidget::setMaximum(double m) { setRange(min_, m); }

void GaugeWidget::setRange(double min, double max) {
    if (min >= max) {
        return;
    }
    min_ = min;
    max_ = max;
    value_ = qBound(min_, value_, max_);
    rebuildBackground();
    update();
}

void GaugeWidget::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    rebuildBackground();
}

void GaugeWidget::rebuildBackground() {
    if (width() <= 0 || height() <= 0) {
        return;
    }
    background_ = QPixmap(size());
    background_.fill(Qt::transparent);

    QPainter p(&background_);
    p.setRenderHint(QPainter::Antialiasing);

    const int side = qMin(width(), height());
    const double cx = width() / 2.0;
    const double cy = height() / 2.0;
    const double radius = side * 0.36;
    const QRectF arcRect(cx - radius, cy - radius, radius * 2, radius * 2);

    // 270° 弧（从 225° 顺时针到 -45°，即速度表形状）
    p.setPen(QPen(palette().color(QPalette::Text), side * 0.03));
    p.drawArc(arcRect, 225 * 16, -270 * 16);

    // 刻度
    const double rOuter = radius;
    const double rInner = radius * 0.88;
    for (int i = 0; i <= 10; ++i) {
        const double ratio = i / 10.0;
        const double deg = 225.0 - 270.0 * ratio;
        const double rad = deg * M_PI / 180.0;
        p.drawLine(QPointF(cx + rInner * cos(rad), cy - rInner * sin(rad)),
                   QPointF(cx + rOuter * cos(rad), cy - rOuter * sin(rad)));
    }
}

void GaugeWidget::paintEvent(QPaintEvent* e) {
    Q_UNUSED(e)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!background_.isNull()) {
        p.drawPixmap(0, 0, background_);
    }

    const int side = qMin(width(), height());
    const double cx = width() / 2.0;
    const double cy = height() / 2.0;
    const double radius = side * 0.36;

    // 指针
    const double ratio = (value_ - min_) / (max_ - min_);
    const double deg = 225.0 - 270.0 * ratio;
    const double rad = deg * M_PI / 180.0;
    p.setPen(QPen(Qt::red, 2));
    p.drawLine(QPointF(cx, cy), QPointF(cx + radius * cos(rad), cy - radius * sin(rad)));

    // 数值
    p.setPen(palette().color(QPalette::Text));
    const QRectF textRect(cx - radius * 0.6, cy + radius * 0.2, radius * 1.2, radius * 0.5);
    p.drawText(textRect, Qt::AlignCenter, QString::number(value_, 'f', 1));
}
