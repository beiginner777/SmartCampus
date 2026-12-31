#pragma once

#include <QWidget>

// 拓扑图：节点（圆角矩形 + 标签）+ 连线。简单圆形布局。
class TopologyWidget : public QWidget {
    Q_OBJECT
public:
    explicit TopologyWidget(QWidget* parent = nullptr);

    void setNodes(const QStringList& nodes);
    void setEdges(const QList<QPair<int, int>>& edges);

protected:
    void paintEvent(QPaintEvent* e) override;

private:
    QStringList nodes_;
    QList<QPair<int, int>> edges_;
};
