#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QString>

// 字段级 JSON diff：递归比较两个对象，输出增/删/改条目。
// 纯函数，供配置快照对比与 tst_config 单测。

struct JsonDiffEntry {
    enum class Kind { Added, Removed, Changed };
    Kind kind = Kind::Changed;
    QString path;      // 字段路径，如 "fence_radius" 或 "risk.threshold"
    QJsonValue oldValue;
    QJsonValue newValue;
};

QList<JsonDiffEntry> jsonDiff(const QJsonObject& oldObj, const QJsonObject& newObj);
