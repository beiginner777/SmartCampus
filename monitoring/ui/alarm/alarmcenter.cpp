#include "alarmcenter.h"

#include <QAbstractItemView>
#include <QDateTime>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>
#include <QStyleFactory>

#include "alarmtablemodel.h"
#include "sqlrepository.h"

AlarmCenter::AlarmCenter(SqlRepository* repo, QWidget* parent)
    : QWidget(parent), repo_(repo) {
    model_ = new AlarmTableModel(this);
    view_ = new QTableView(this);
    view_->setModel(model_);
    view_->setSelectionBehavior(QAbstractItemView::SelectRows); // 点任意格子选中整行
    view_->setSelectionMode(QAbstractItemView::SingleSelection); // 一次只能选一行
    view_->setEditTriggers(QAbstractItemView::NoEditTriggers); // 禁止编辑
    view_->horizontalHeader()->setStretchLastSection(true); // 最后一列自动拉伸填满剩余宽度——避免右侧留白
    view_->setColumnWidth(AlarmTableModel::Level, 60); // 设置每一个列属性的宽度
    view_->setColumnWidth(AlarmTableModel::Source, 100);
    view_->setColumnWidth(AlarmTableModel::Code, 70);
    view_->setColumnWidth(AlarmTableModel::Count, 60);
    view_->setColumnWidth(AlarmTableModel::Status, 80);
    view_->setColumnWidth(AlarmTableModel::LastTime, 120);
    view_->horizontalHeader()->setStyle(QStyleFactory::create("Fusion"));

    confirmBtn_ = new QPushButton(QStringLiteral("确认"), this);
    muteBtn_ = new QPushButton(QStringLiteral("静音"), this);
    clearBtn_ = new QPushButton(QStringLiteral("清除已处理"), this);
    injectBtn_ = new QPushButton(QStringLiteral("注入测试告警"), this);
    connect(confirmBtn_, &QPushButton::clicked, this, &AlarmCenter::onConfirm);
    connect(muteBtn_, &QPushButton::clicked, this, &AlarmCenter::onMute);
    connect(clearBtn_, &QPushButton::clicked, this, &AlarmCenter::onClearResolved);
    connect(injectBtn_, &QPushButton::clicked, this, &AlarmCenter::onInjectTestAlarm);

    auto* toolbar = new QHBoxLayout();
    toolbar->addWidget(confirmBtn_);
    toolbar->addWidget(muteBtn_);
    toolbar->addWidget(clearBtn_);
    toolbar->addStretch();
    toolbar->addWidget(injectBtn_);

    auto* root = new QVBoxLayout(this);
    root->addLayout(toolbar);
    root->addWidget(view_);

    connect(repo_, &SqlRepository::alarmsLoaded, this, &AlarmCenter::onAlarmsLoaded);
}

void AlarmCenter::reload() {
    repo_->queryAlarms();
}

void AlarmCenter::reportAlarm(const QString& source, const QString& subject, quint32 code,
                              AlarmLevel level, const QString& message) {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const AlarmSuppressor::Result r = suppressor_.process(source, subject, code, level, message, now);
    model_->upsert(r.record);
    repo_->upsertAlarm(r.record.source, r.record.subject, r.record.code,
                       static_cast<int>(r.record.level), r.record.message,
                       r.record.count, static_cast<int>(r.record.status),
                       r.record.firstTs, r.record.lastTs);
}

void AlarmCenter::onConfirm() {
    const int row = view_->currentIndex().row();
    if (row < 0) {
        return;
    }
    const AlarmRecord rec = currentRowRecord(row);
    model_->updateStatus(row, AlarmStatus::Confirmed);
    suppressor_.updateStatus(rec.source, rec.subject, rec.code, AlarmStatus::Confirmed);
    repo_->updateAlarmStatus(rec.source, rec.subject, rec.code, static_cast<int>(AlarmStatus::Confirmed));
}

void AlarmCenter::onMute() {
    const int row = view_->currentIndex().row();
    if (row < 0) {
        return;
    }
    const AlarmRecord rec = currentRowRecord(row);
    model_->updateStatus(row, AlarmStatus::Muted);
    suppressor_.updateStatus(rec.source, rec.subject, rec.code, AlarmStatus::Muted);
    repo_->updateAlarmStatus(rec.source, rec.subject, rec.code, static_cast<int>(AlarmStatus::Muted));
}

void AlarmCenter::onClearResolved() {
    // 移除已处理（确认/静音）的行
    for (int i = model_->rowCount() - 1; i >= 0; --i) {
        const AlarmRecord rec = model_->at(i);
        if (rec.status != AlarmStatus::Active) {
            model_->removeAt(i);
            suppressor_.release(rec.source, rec.subject, rec.code);
            repo_->removeAlarm(rec.source, rec.subject, rec.code);
        }
    }
}

void AlarmCenter::onInjectTestAlarm() {
    // 测试用：注入几条告警，演示分级 + 同源抑制 + 状态流转
    ++testSeq_;
    switch (testSeq_ % 4) {
    case 0:
        reportAlarm(QStringLiteral("plugin"), QStringLiteral("liblinejson.dll"), 0,
                    AlarmLevel::Critical, QStringLiteral("插件加载失败"));
        break;
    case 1:
        // 连续两次同源（同 source+subject+code），演示抑制计数
        reportAlarm(QStringLiteral("network"), QStringLiteral("127.0.0.1:9000"), 5,
                    AlarmLevel::Warning, QStringLiteral("网关断连"));
        reportAlarm(QStringLiteral("network"), QStringLiteral("127.0.0.1:9000"), 5,
                    AlarmLevel::Warning, QStringLiteral("网关断连"));
        break;
    case 2:
        // 同 source+code 但不同 subject → 两条独立告警
        reportAlarm(QStringLiteral("network"), QStringLiteral("127.0.0.1:9000"), 5,
                    AlarmLevel::Warning, QStringLiteral("网关断连"));
        reportAlarm(QStringLiteral("network"), QStringLiteral("127.0.0.1:9001"), 5,
                    AlarmLevel::Warning, QStringLiteral("网关断连"));
        break;
    default:
        reportAlarm(QStringLiteral("error_code"), QStringLiteral("gate"), 0x8000,
                    AlarmLevel::Info, QStringLiteral("错误码突增"));
        break;
    }
}

void AlarmCenter::onAlarmsLoaded(const QVariantList& rows) {
    QList<AlarmRecord> records;
    for (const QVariant& v : rows) {
        const QVariantMap m = v.toMap();
        AlarmRecord rec;
        rec.id = m.value(QStringLiteral("id")).toLongLong();
        rec.source = m.value(QStringLiteral("source")).toString();
        rec.subject = m.value(QStringLiteral("subject")).toString();
        rec.code = m.value(QStringLiteral("code")).toUInt();
        rec.level = static_cast<AlarmLevel>(m.value(QStringLiteral("level")).toInt());
        rec.message = m.value(QStringLiteral("message")).toString();
        rec.count = m.value(QStringLiteral("count")).toInt();
        rec.status = static_cast<AlarmStatus>(m.value(QStringLiteral("status")).toInt());
        rec.firstTs = m.value(QStringLiteral("first_ts")).toLongLong();
        rec.lastTs = m.value(QStringLiteral("last_ts")).toLongLong();
        records.append(rec);
    }
    model_->setRecords(records);
    suppressor_.seed(records);
}

AlarmRecord AlarmCenter::currentRowRecord(int row) const {
    return model_->at(row);
}
