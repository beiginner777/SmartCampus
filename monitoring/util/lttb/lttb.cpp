#include "lttb.h"

#include <QtGlobal>

namespace {

double triangleArea(const QPointF& a, const QPointF& b, const QPointF& c) {
    return qAbs((b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x())) * 0.5;
}

}  // namespace

std::vector<QPointF> lttbDownsample(const std::vector<QPointF>& data, int threshold) {
    const int n = int(data.size());
    if (threshold >= n || threshold <= 2) {
        return data;
    }

    std::vector<QPointF> out;
    out.reserve(threshold);
    out.push_back(data.front());  // 首点固定保留

    const int bucketCount = threshold - 2;
    const double bucketSize = double(n - 2) / bucketCount;

    int prev = 0;  // 上一个选中点索引
    for (int i = 0; i < bucketCount; ++i) {
        const int start = 1 + int(i * bucketSize);
        const int end = 1 + int((i + 1) * bucketSize);

        // 下一桶的平均点（三角形右侧顶点）
        const int nextEnd = qMin(n - 1, end + int(bucketSize) + 1);
        double avgX = 0;
        double avgY = 0;
        int cnt = 0;
        for (int j = end; j < nextEnd; ++j) {
            avgX += data[j].x();
            avgY += data[j].y();
            ++cnt;
        }
        if (cnt == 0) {
            avgX = data[n - 1].x();
            avgY = data[n - 1].y();
        } else {
            avgX /= cnt;
            avgY /= cnt;
        }
        const QPointF avg(avgX, avgY);

        // 当前桶里选三角形面积最大的点
        int chosen = start;
        double maxArea = -1;
        for (int j = start; j < end && j < n - 1; ++j) {
            const double area = triangleArea(data[prev], data[j], avg);
            if (area > maxArea) {
                maxArea = area;
                chosen = j;
            }
        }
        out.push_back(data[chosen]);
        prev = chosen;
    }

    out.push_back(data.back());  // 尾点固定保留
    return out;
}
