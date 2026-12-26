#include "ledwidget.h"

#include <QPainter>
#include <QRadialGradient>

LedWidget::LedWidget(QWidget* parent) : QWidget(parent) {
    setFixedSize(20, 20);
}

void LedWidget::setOn(bool on) {
    if (on_ == on) {
        return;
    }
    on_ = on;
    update();
}

void LedWidget::setColor(const QColor& c) {
    if (color_ == c) {
        return;
    }
    color_ = c;
    update();
}

void LedWidget::paintEvent(QPaintEvent* e) {
    Q_UNUSED(e)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF r = rect().adjusted(2, 2, -2, -2);
    const double d = qMin(r.width(), r.height());
    const QRectF circle(r.center().x() - d / 2, r.center().y() - d / 2, d, d);

    const QColor c = on_ ? color_ : QColor(80, 80, 80);
    QRadialGradient grad(circle.center(), d / 2);
    grad.setColorAt(0.0, c.lighter(160));
    grad.setColorAt(1.0, c.darker(160));

    p.setBrush(grad);
    p.setPen(QPen(c.darker(220), 1));
    p.drawEllipse(circle);
}
