#pragma once

#include <QPointF>

#include "qcustomplot.h"
#include "ringbuffer.h"

class QTimer;

// 实时曲线：环形缓冲存最近 N 点，QTimer 定时用 LTTB 抽稀后重绘。
class RealTimeCurve : public QCustomPlot {
    Q_OBJECT
public:
    explicit RealTimeCurve(QWidget* parent = nullptr);

    void appendPoint(double x, double y);  // 线程安全（RingBuffer 有锁）
    void setDisplayPoints(int n);          // LTTB 抽稀后的显示点数

private:
    void refresh();

    RingBuffer<QPointF> buffer_;
    int displayPoints_ = 500;
    QTimer* refreshTimer_ = nullptr;
};
