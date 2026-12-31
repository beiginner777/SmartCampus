#include "jsondiff.h"

namespace {

// 递归比较；prefix 为父路径（如 "risk."），空串表示顶层。
void diffRecursive(const QJsonObject& oldObj, const QJsonObject& newObj,
                   const QString& prefix, QList<JsonDiffEntry>& out) {
    // 遍历 newObj：Added / Changed
    for (auto it = newObj.begin(); it != newObj.end(); ++it) {
        const QString key = it.key();
        const QString path = prefix.isEmpty() ? key : prefix + QLatin1Char('.') + key;
        const QJsonValue newVal = it.value();

        if (!oldObj.contains(key)) {
            out.append({JsonDiffEntry::Kind::Added, path, QJsonValue(), newVal});
            continue;
        }

        const QJsonValue oldVal = oldObj.value(key);
        if (oldVal == newVal) {
            continue;  // 相同，无 diff
        }
        if (oldVal.isObject() && newVal.isObject()) {
            diffRecursive(oldVal.toObject(), newVal.toObject(), path, out);
        } else {
            out.append({JsonDiffEntry::Kind::Changed, path, oldVal, newVal});
        }
    }

    // 遍历 oldObj：Removed（newObj 里没有的键）
    for (auto it = oldObj.begin(); it != oldObj.end(); ++it) {
        const QString key = it.key();
        if (newObj.contains(key)) {
            continue;  // 上面已处理
        }
        const QString path = prefix.isEmpty() ? key : prefix + QLatin1Char('.') + key;
        out.append({JsonDiffEntry::Kind::Removed, path, it.value(), QJsonValue()});
    }
}

}  // namespace

QList<JsonDiffEntry> jsonDiff(const QJsonObject& oldObj, const QJsonObject& newObj) {
    QList<JsonDiffEntry> out;
    diffRecursive(oldObj, newObj, QString(), out);
    return out;
}
