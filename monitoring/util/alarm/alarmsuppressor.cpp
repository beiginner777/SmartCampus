#include "alarmsuppressor.h"

AlarmSuppressor::AlarmSuppressor(qint64 windowMs) : windowMs_(windowMs > 0 ? windowMs : 1) {}

AlarmSuppressor::Result AlarmSuppressor::process(const QString& source, const QString& subject,
                                                 quint32 code, AlarmLevel level,
                                                 const QString& message, qint64 ts) {
    const QString k = key(source, subject, code);
    auto it = recent_.find(k);

    if (it != recent_.end() && ts - it->lastTs <= windowMs_) {
        // 窗口内同源 → 合并计数，级别取更严重，消息/时间更新
        AlarmRecord rec = it.value();
        rec.count += 1;
        rec.lastTs = ts;
        if (levelRank(level) > levelRank(rec.level)) {
            rec.level = level;
        }
        if (!message.isEmpty()) {
            rec.message = message;
        }
        recent_[k] = rec;
        return {Action::Merged, rec};
    }

    // 新告警（或窗口已过期，视为新告警）
    AlarmRecord rec;
    rec.source = source;
    rec.subject = subject;
    rec.code = code;
    rec.level = level;
    rec.message = message;
    rec.count = 1;
    rec.status = AlarmStatus::Active;
    rec.firstTs = ts;
    rec.lastTs = ts;
    recent_[k] = rec;
    return {Action::New, rec};
}

void AlarmSuppressor::seed(const QList<AlarmRecord>& records) {
    recent_.clear();
    for (const AlarmRecord& rec : records) {
        recent_.insert(key(rec.source, rec.subject, rec.code), rec);
    }
}

bool AlarmSuppressor::updateStatus(const QString& source, const QString& subject, quint32 code,
                                   AlarmStatus status) {
    const QString k = key(source, subject, code);
    auto it = recent_.find(k);
    if (it == recent_.end()) {
        return false;
    }
    it->status = status;
    return true;
}

bool AlarmSuppressor::release(const QString& source, const QString& subject, quint32 code) {
    return recent_.remove(key(source, subject, code)) > 0;
}

void AlarmSuppressor::reset() {
    recent_.clear();
}

int AlarmSuppressor::size() const {
    return recent_.size();
}

QString AlarmSuppressor::key(const QString& source, const QString& subject, quint32 code) {
    // 用 '\x1f'（单元分隔符）分隔，避免 source/subject 内含 ':'（如 ip:port）时产生歧义
    return source + QChar(0x1f) + subject + QChar(0x1f) + QString::number(code);
}

int AlarmSuppressor::levelRank(AlarmLevel l) {
    return static_cast<int>(l);
}
