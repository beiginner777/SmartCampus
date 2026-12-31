#include "levelbarwidget.h"

#include <QPainter>

LevelBarWidget::LevelBarWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(24, 80);
}

void LevelBarWidget::setValue(double v) {
    v = qBound(min_, v, max_);
    if (qFuzzyCompare(v, value_)) {
        return;
    }
    value_ = v;
    update();
}

void LevelBarWidget::setThreshold(double t) {
    threshold_ = t;
    update();
}

void LevelBarWidget::setMinimum(double m) { setRange(m, max_); }
void LevelBarWidget::setMaximum(double m) { setRange(min_, m); }

void LevelBarWidget::setRange(double min, double max) {
    if (min >= max) {
        return;
    }
    min_ = min;
    max_ = max;
    value_ = qBound(min_, value_, max_);
    update();
}

void LevelBarWidget::paintEvent(QPaintEvent* e) {
    Q_UNUSED(e)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF bar = rect().adjusted(2, 2, -2, -2);

    // 背景
    p.setPen(QPen(palette().color(QPalette::Mid), 1));
    p.setBrush(palette().color(QPalette::Base));
    p.drawRect(bar);

    // 填充
    const double ratio = (value_ - min_) / (max_ - min_);
    const double fillH = bar.height() * ratio;
    const QRectF fill(bar.left(), bar.bottom() - fillH, bar.width(), fillH);
    const bool over = value_ > threshold_;
    p.fillRect(fill, over ? QColor(220, 60, 60) : QColor(60, 160, 80));

    // 阈值线
    const double thY = bar.bottom() - bar.height() * (threshold_ - min_) / (max_ - min_);
    p.setPen(QPen(Qt::yellow, 2));
    p.drawLine(bar.left(), thY, bar.right(), thY);
}
