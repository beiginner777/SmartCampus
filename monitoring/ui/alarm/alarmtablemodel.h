#pragma once

#include <QAbstractTableModel>
#include <QList>

#include "alarmtypes.h"

// 告警列表 Model：QList<AlarmRecord> + 按 (source, code) upsert，供 QTableView 展示。
class AlarmTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column {
        Level = 0,
        Source,
        Subject,
        Code,
        Message,
        Count,
        Status,
        LastTime,
        ColumnCount,
    };

    explicit AlarmTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // 按 (source, code) upsert：存在则覆盖（count 已聚合），不存在则追加一行。
    void upsert(const AlarmRecord& rec);

    // 整表替换（从 SQLite 加载历史）
    void setRecords(const QList<AlarmRecord>& records);

    // 更新某行状态 / 删除某行
    void updateStatus(int row, AlarmStatus status);
    void removeAt(int row);

    const AlarmRecord& at(int row) const;

private:
    QList<AlarmRecord> records_;
};
