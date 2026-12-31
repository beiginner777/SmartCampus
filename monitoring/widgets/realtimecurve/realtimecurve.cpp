#include "realtimecurve.h"

#include <QTimer>

#include "lttb.h"

RealTimeCurve::RealTimeCurve(QWidget* parent) : QCustomPlot(parent), buffer_(10000) {
    addGraph();
    xAxis->setLabel(QStringLiteral("x"));
    yAxis->setLabel(QStringLiteral("y"));

    refreshTimer_ = new QTimer(this);
    refreshTimer_->setInterval(100);  // 100ms 合并刷新
    connect(refreshTimer_, &QTimer::timeout, this, &RealTimeCurve::refresh);
    refreshTimer_->start();
}

void RealTimeCurve::appendPoint(double x, double y) {
    buffer_.push(QPointF(x, y));
}

void RealTimeCurve::setDisplayPoints(int n) {
    displayPoints_ = qMax(2, n);
}

void RealTimeCurve::refresh() {
    std::vector<QPointF> data = buffer_.toVector();
    if (int(data.size()) > displayPoints_) {
        data = lttbDownsample(data, displayPoints_);
    }

    QVector<double> xs;
    QVector<double> ys;
    xs.reserve(int(data.size()));
    ys.reserve(int(data.size()));
    for (const QPointF& p : data) {
        xs.append(p.x());
        ys.append(p.y());
    }
    graph(0)->setData(xs, ys);
    rescaleAxes();
    replot();
}
