#include "sqlrepository.h"

#include <QDateTime>
#include <QDebug>
#include <QVariant>

SqlRepository::SqlRepository(StorageWorker* storage, QObject* parent)
    : QObject(parent), storage_(storage) {
    connect(storage_, &StorageWorker::queryResult, this, &SqlRepository::onQueryResult);
    connect(storage_, &StorageWorker::queryError, this, &SqlRepository::onQueryError);
}

void SqlRepository::createSchema() {
    storage_->submit(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS protocol_log("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  msg_type INTEGER NOT NULL,"
        "  body TEXT NOT NULL,"
        "  ts INTEGER NOT NULL)"));
    storage_->submit(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS config_snapshot("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  version TEXT NOT NULL,"
        "  data TEXT NOT NULL,"
        "  ts INTEGER NOT NULL)"));
    storage_->submit(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS alarm("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  source TEXT NOT NULL,"
        "  subject TEXT NOT NULL DEFAULT '',"
        "  code INTEGER NOT NULL,"
        "  level INTEGER NOT NULL,"
        "  message TEXT NOT NULL,"
        "  count INTEGER NOT NULL DEFAULT 1,"
        "  status INTEGER NOT NULL DEFAULT 0,"
        "  first_ts INTEGER NOT NULL,"
        "  last_ts INTEGER NOT NULL,"
        "  UNIQUE(source, subject, code))"));
    storage_->submit(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS audit_log("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  action TEXT NOT NULL,"
        "  operator TEXT NOT NULL,"
        "  detail TEXT NOT NULL,"
        "  ts INTEGER NOT NULL)"));
}

void SqlRepository::flush() {
    storage_->flush();
}

void SqlRepository::insertProtocolLog(quint16 msgType, const QString& body) {
    storage_->submit(
        QStringLiteral("INSERT INTO protocol_log(msg_type, body, ts) VALUES(?, ?, ?)"),
        {msgType, body, QDateTime::currentMSecsSinceEpoch()});
}

void SqlRepository::saveConfigSnapshot(const QString& version, const QByteArray& json) {
    storage_->submit(
        QStringLiteral("INSERT INTO config_snapshot(version, data, ts) VALUES(?, ?, ?)"),
        {version, QString::fromUtf8(json), QDateTime::currentMSecsSinceEpoch()});
}

void SqlRepository::queryProtocolLogs(int limit) {
    const qint64 id = storage_->query(
        QStringLiteral("SELECT msg_type, body, ts FROM protocol_log ORDER BY ts DESC LIMIT ?"),
        {limit});
    pending_.insert(id, QueryType::ProtocolLogs);
}

void SqlRepository::upsertAlarm(const QString& source, const QString& subject, quint32 code,
                                int level, const QString& message, int count, int status,
                                qint64 firstTs, qint64 lastTs) {
    storage_->submit(QStringLiteral(
        "INSERT INTO alarm(source, subject, code, level, message, count, status, first_ts, last_ts) "
        "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(source, subject, code) DO UPDATE SET "
        "  level=excluded.level, message=excluded.message, count=excluded.count, "
        "  status=excluded.status, last_ts=excluded.last_ts"),
        {source, subject, code, level, message, count, status, firstTs, lastTs});
}

void SqlRepository::updateAlarmStatus(const QString& source, const QString& subject, quint32 code,
                                      int status) {
    storage_->submit(QStringLiteral("UPDATE alarm SET status=? WHERE source=? AND subject=? AND code=?"),
                     {status, source, subject, code});
}

void SqlRepository::removeAlarm(const QString& source, const QString& subject, quint32 code) {
    storage_->submit(QStringLiteral("DELETE FROM alarm WHERE source=? AND subject=? AND code=?"),
                     {source, subject, code});
}

void SqlRepository::queryAlarms() {
    const qint64 id = storage_->query(QStringLiteral(
        "SELECT id, source, subject, code, level, message, count, status, first_ts, last_ts "
        "FROM alarm ORDER BY last_ts DESC"));
    pending_.insert(id, QueryType::Alarms);
}

void SqlRepository::queryConfigSnapshots() {
    const qint64 id = storage_->query(QStringLiteral(
        "SELECT version, data, ts FROM config_snapshot ORDER BY ts ASC"));
    pending_.insert(id, QueryType::ConfigSnapshots);
}

void SqlRepository::insertAuditLog(const QString& action, const QString& op, const QString& detail) {
    storage_->submit(QStringLiteral("INSERT INTO audit_log(action, operator, detail, ts) VALUES(?, ?, ?, ?)"),
                     {action, op, detail, QDateTime::currentMSecsSinceEpoch()});
}

void SqlRepository::queryAuditLogs() {
    const qint64 id = storage_->query(QStringLiteral(
        "SELECT action, operator, detail, ts FROM audit_log ORDER BY ts DESC"));
    pending_.insert(id, QueryType::AuditLogs);
}

void SqlRepository::onQueryResult(qint64 requestId, const QVariantList& rows) {
    switch (pending_.take(requestId)) {
    case QueryType::ProtocolLogs:
        emit protocolLogsLoaded(rows);
        break;
    case QueryType::Alarms:
        emit alarmsLoaded(rows);
        break;
    case QueryType::ConfigSnapshots:
        emit configSnapshotsLoaded(rows);
        break;
    case QueryType::AuditLogs:
        emit auditLogsLoaded(rows);
        break;
    }
}

void SqlRepository::onQueryError(qint64 requestId, const QString& error) {
    pending_.remove(requestId);
    qWarning() << "SqlRepository query failed:" << error;
}
