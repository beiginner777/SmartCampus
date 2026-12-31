#include "topologywidget.h"

#include <QPainter>
#include <QtMath>

TopologyWidget::TopologyWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(200, 160);
}

void TopologyWidget::setNodes(const QStringList& nodes) {
    nodes_ = nodes;
    update();
}

void TopologyWidget::setEdges(const QList<QPair<int, int>>& edges) {
    edges_ = edges;
    update();
}

void TopologyWidget::paintEvent(QPaintEvent* e) {
    Q_UNUSED(e)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int n = nodes_.size();
    if (n == 0) {
        return;
    }

    const QPointF center(width() / 2.0, height() / 2.0);
    const double radius = qMin(width(), height()) * 0.35;

    // 节点位置（圆形布局）
    QVector<QPointF> positions(n);
    for (int i = 0; i < n; ++i) {
        const double angle = 2 * M_PI * i / n - M_PI / 2;
        positions[i] = QPointF(center.x() + radius * cos(angle), center.y() + radius * sin(angle));
    }

    // 连线
    p.setPen(QPen(palette().color(QPalette::Mid), 1));
    for (const auto& edge : edges_) {
        if (edge.first < n && edge.second < n) {
            p.drawLine(positions[edge.first], positions[edge.second]);
        }
    }

    // 节点
    p.setPen(QPen(palette().color(QPalette::Text), 1));
    for (int i = 0; i < n; ++i) {
        const QRectF nodeRect(positions[i].x() - 24, positions[i].y() - 12, 48, 24);
        p.setBrush(palette().color(QPalette::Button));
        p.drawRoundedRect(nodeRect, 4, 4);
        p.drawText(nodeRect, Qt::AlignCenter, nodes_[i]);
    }
}
