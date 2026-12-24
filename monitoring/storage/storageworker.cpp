#include "storageworker.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QVariant>

StorageWorker::StorageWorker(const QString& dbPath) : dbPath_(dbPath) {}

StorageWorker::~StorageWorker() {
    stop();  // 先停线程，再清理连接（线程已停，关闭安全）
    if (db_.isOpen()) {
        db_.close();
    }
}

void StorageWorker::submit(const QString& sql, const QVariantList& params) {
    QMetaObject::invokeMethod(this, "doExecute", Qt::QueuedConnection,
                              Q_ARG(QString, sql), Q_ARG(QVariantList, params));
}

void StorageWorker::flush() {
    QMetaObject::invokeMethod(this, "doFlush", Qt::QueuedConnection);
}

qint64 StorageWorker::query(const QString& sql, const QVariantList& params) {
    const qint64 id = nextRequestId_.fetchAndAddRelaxed(1) + 1;  // 从 1 开始
    QMetaObject::invokeMethod(this, "doQuery", Qt::QueuedConnection,
                              Q_ARG(qint64, id), Q_ARG(QString, sql), Q_ARG(QVariantList, params));
    return id;
}

void StorageWorker::onStarted() {
    // 每线程独立连接：连接必须在本 worker 线程内创建
    db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("storage"));
    db_.setDatabaseName(dbPath_);
    if (!db_.open()) {
        emit initialized(false, db_.lastError().text());
        return;
    }

    QSqlQuery q(db_);
    q.exec(QStringLiteral("PRAGMA journal_mode=WAL"));   // WAL：写操作先写 -wal 文件，读操作不阻塞写、写不阻塞读，读写并发更好
    q.exec(QStringLiteral("PRAGMA synchronous=NORMAL"));  // WAL：推迟wal文件和数据库文件的同步时机
    emit initialized(true, QString());
}

void StorageWorker::doExecute(const QString& sql, const QVariantList& params) {
    if (!db_.isOpen()) {
        return;
    }
    beginBatch();

    QSqlQuery q(db_);
    q.prepare(sql);
    for (const QVariant& p : params) {
        q.addBindValue(p);
    }
    if (!q.exec()) {
        emit writeFailed(sql, q.lastError().text());
        return;
    }

    if (++pendingCount_ >= maxBatchSize_) {
        commitBatch();
    }
}

void StorageWorker::doFlush() {
    commitBatch();
}

void StorageWorker::doQuery(qint64 requestId, const QString& sql, const QVariantList& params) {
    if (!db_.isOpen()) {
        emit queryError(requestId, QStringLiteral("db not open"));
        return;
    }

    QSqlQuery q(db_);
    q.prepare(sql);
    for (const QVariant& p : params) {
        q.addBindValue(p);
    }
    if (!q.exec()) {
        emit queryError(requestId, q.lastError().text());
        return;
    }

    QVariantList rows;
    while (q.next()) {
        QVariantMap row;
        const QSqlRecord rec = q.record();
        for (int i = 0; i < rec.count(); ++i) {
            row.insert(rec.fieldName(i), rec.value(i));
        }
        rows.append(row);
    }
    emit queryResult(requestId, rows);
}

void StorageWorker::beginBatch() {
    if (inBatch_) {
        return;
    }
    db_.transaction();
    inBatch_ = true;
}

void StorageWorker::commitBatch() {
    if (!inBatch_) {
        return;
    }
    db_.commit();
    inBatch_ = false;
    pendingCount_ = 0;
}
