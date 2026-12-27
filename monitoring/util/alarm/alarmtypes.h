#pragma once

#include <QString>
#include <QtGlobal>

// 告警领域类型：告警分级、处理状态、聚合后的告警记录。
// 纯数据/枚举，不依赖 Qt GUI，供同源抑制器、Model、存储层共用。

enum class AlarmLevel {
    Info = 0,      // 提示
    Warning = 1,   // 警告
    Critical = 2,  // 严重
};

enum class AlarmStatus {
    Active = 0,     // 未处理
    Confirmed = 1,  // 已确认
    Muted = 2,      // 已静音
};

// 告警唯一标识 = (source, subject, code) 三元组：
//   source  —— 告警类别（plugin / network / error_code ...）
//   subject —— 告警主体/实例，在 source 类别内进一步区分"是哪个对象出的问题"
//   code    —— 告警码 / 错误码
//
// subject 取值来源（由 reportAlarm() 调用点决定）：
//   - 插件加载失败  → 插件文件名（如 "liblinejson.dll"）
//   - 连接异常      → 连接端点（如 "127.0.0.1:9000"）
//   - 错误码突增    → 产生错误码的节点名（如 "gate" / "main" / "agent"）
//   - 无具体实例    → 空串 ""，退化为按 (source, code) 聚合
// subject 取值范围：
//   - QString，可为空；空串表示"无实例维度"。
//   - 不设统一枚举（告警源开放），约定填能唯一定位实例的标识（文件名 / ip:port / 节点名 / uid）。
struct AlarmRecord {
    qint64 id = -1;                 // DB 主键；-1 表示尚未落库
    QString source;                 // 告警类别：plugin / network / error_code ...
    QString subject;                // 告警主体/实例
    quint32 code = 0;               // 告警码 / 错误码
    AlarmLevel level = AlarmLevel::Info;
    QString message;
    int count = 1;                  // 同源合并计数
    AlarmStatus status = AlarmStatus::Active;
    qint64 firstTs = 0;             // 首次发生（ms since epoch）
    qint64 lastTs = 0;              // 最近发生（ms since epoch）
};
