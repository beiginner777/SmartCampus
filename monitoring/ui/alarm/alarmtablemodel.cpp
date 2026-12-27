#include "alarmtablemodel.h"

#include <QColor>
#include <QDateTime>
#include <QVariant>

AlarmTableModel::AlarmTableModel(QObject* parent) : QAbstractTableModel(parent) {}

int AlarmTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : records_.size();
}

int AlarmTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant AlarmTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= records_.size()) {
        return {};
    }
    const AlarmRecord& rec = records_.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case Level:
            switch (rec.level) {
            case AlarmLevel::Info: return QStringLiteral("提示");
            case AlarmLevel::Warning: return QStringLiteral("警告");
            case AlarmLevel::Critical: return QStringLiteral("严重");
            }
            return {};
        case Source:
            return rec.source;
        case Subject:
            return rec.subject;
        case Code:
            return QString::number(rec.code);
        case Message:
            return rec.message;
        case Count:
            return rec.count;
        case Status:
            switch (rec.status) {
            case AlarmStatus::Active: return QStringLiteral("未处理");
            case AlarmStatus::Confirmed: return QStringLiteral("已确认");
            case AlarmStatus::Muted: return QStringLiteral("已静音");
            }
            return {};
        case LastTime:
            return QDateTime::fromMSecsSinceEpoch(rec.lastTs).toString(QStringLiteral("MM-dd HH:mm:ss"));
        }
    } else if (role == Qt::ForegroundRole && index.column() == Level) {
        switch (rec.level) {
        case AlarmLevel::Critical: return QColor(0xff, 0x5c, 0x5c);
        case AlarmLevel::Warning: return QColor(0xff, 0xca, 0x5c);
        case AlarmLevel::Info: return QColor(0x9a, 0x9a, 0x9a);
        }
    }
    return {};
}

QVariant AlarmTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
    case Level: return QStringLiteral("级别");
    case Source: return QStringLiteral("来源");
    case Subject: return QStringLiteral("主体");
    case Code: return QStringLiteral("错误码");
    case Message: return QStringLiteral("消息");
    case Count: return QStringLiteral("计数");
    case Status: return QStringLiteral("状态");
    case LastTime: return QStringLiteral("最近时间");
    }
    return {};
}

void AlarmTableModel::upsert(const AlarmRecord& rec) {
    for (int i = 0; i < records_.size(); ++i) {
        if (records_[i].source == rec.source && records_[i].subject == rec.subject && records_[i].code == rec.code) {
            records_[i] = rec;
            emit dataChanged(index(i, 0), index(i, ColumnCount - 1));
            return;
        }
    }
    beginInsertRows(QModelIndex(), records_.size(), records_.size());
    records_.append(rec);
    endInsertRows();
}

void AlarmTableModel::setRecords(const QList<AlarmRecord>& records) {
    beginResetModel();
    records_ = records;
    endResetModel();
}

void AlarmTableModel::updateStatus(int row, AlarmStatus status) {
    if (row < 0 || row >= records_.size()) {
        return;
    }
    records_[row].status = status;
    emit dataChanged(index(row, Status), index(row, Status));
}

void AlarmTableModel::removeAt(int row) {
    if (row < 0 || row >= records_.size()) {
        return;
    }
    beginRemoveRows(QModelIndex(), row, row);
    records_.removeAt(row);
    endRemoveRows();
}

const AlarmRecord& AlarmTableModel::at(int row) const {
    return records_.at(row);
}
