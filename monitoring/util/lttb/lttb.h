#pragma once

#include <QPointF>
#include <vector>

// LTTB（Largest-Triangle-Three-Buckets）降采样：N 个点抽稀到 threshold 个，尽量保留视觉形状。
std::vector<QPointF> lttbDownsample(const std::vector<QPointF>& data, int threshold);
