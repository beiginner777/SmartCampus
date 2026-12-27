#pragma once

#include <QHash>
#include <QList>
#include <QString>

#include "alarmtypes.h"

// 同源报警抑制：相同 (source, subject, code) 在时间窗口内合并为一条，count 累加，
// 避免同一故障瞬间刷屏（告警风暴）。纯逻辑，无 Qt GUI / 存储依赖，单测覆盖。
//
// 用法：
//   AlarmSuppressor sup(60000);             // 60s 窗口
//   auto r = sup.process("network", "127.0.0.1:9000", 5, AlarmLevel::Warning, "断连", now);
//   // r.action == New   → 新增告警；Merged → 合并到已有告警
class AlarmSuppressor {
public:
    enum class Action { New, Merged };

    struct Result {
        Action action = Action::New;
        AlarmRecord record;  // 聚合后的完整记录（含最新 count）
    };

    explicit AlarmSuppressor(qint64 windowMs = 60000);

    // 喂入一条原始告警事件，返回抑制后的聚合结果。
    Result process(const QString& source, const QString& subject, quint32 code,
                   AlarmLevel level, const QString& message, qint64 ts);

    // 用历史数据初始化窗口（启动时从 SQLite 恢复），后续 process 继续累加 count。
    void seed(const QList<AlarmRecord>& records);

    // 更新某条告警状态（确认/静音）；key 不存在返回 false。
    bool updateStatus(const QString& source, const QString& subject, quint32 code, AlarmStatus status);

    // 释放某条告警（清除/处理后），后续同源事件重新按新告警处理。
    bool release(const QString& source, const QString& subject, quint32 code);

    void reset();
    int size() const;  // 当前窗口内活跃 key 数（测试用）

private:
    static QString key(const QString& source, const QString& subject, quint32 code);
    static int levelRank(AlarmLevel l);  // 级别严重度排序

    qint64 windowMs_;
    QHash<QString, AlarmRecord> recent_;
};
