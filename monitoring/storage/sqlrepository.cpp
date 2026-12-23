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

void SqlRepository::onQueryResult(qint64 requestId, const QVariantList& rows) {
    switch (pending_.take(requestId)) {
    case QueryType::ProtocolLogs:
        emit protocolLogsLoaded(rows);
        break;
    }
}

void SqlRepository::onQueryError(qint64 requestId, const QString& error) {
    pending_.remove(requestId);
    qWarning() << "SqlRepository query failed:" << error;
}
