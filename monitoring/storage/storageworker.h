#pragma once

#include <QAtomicInteger>
#include <QSqlDatabase>
#include <QString>
#include <QVariantList>

#include "baseworker.h"

// SQLite 存储引擎：继承 BaseWorker，自包含（自己管理存储线程）。
// 对外 submit()/flush()（写）、query()（读），内部自动投递到存储线程执行，调用方不碰线程。
//
//   每线程独立连接 —— 连接在 onStarted()（存储线程内）创建；
//   WAL —— PRAGMA journal_mode=WAL；
//   事务批量 —— 多次 submit 攒批，满 100 条或 flush() 时统一 commit。
class StorageWorker : public BaseWorker {
    Q_OBJECT
public:
    explicit StorageWorker(const QString& dbPath);
    ~StorageWorker() override;

    // 写（内部 QueuedConnection 投递到存储线程）
    void submit(const QString& sql, const QVariantList& params = {});
    void flush();

    // 读：异步执行，返回 requestId，结果通过 queryResult/queryError 信号回传
    qint64 query(const QString& sql, const QVariantList& params = {});

signals:
    void initialized(bool ok, const QString& error);
    void writeFailed(const QString& sql, const QString& error);
    void queryResult(qint64 requestId, const QVariantList& rows);  // rows: 每行一个 QVariantMap
    void queryError(qint64 requestId, const QString& error);

protected:
    void onStarted() override;  // 存储线程内：打开连接 + WAL

private slots:
    void doExecute(const QString& sql, const QVariantList& params);
    void doFlush();
    void doQuery(qint64 requestId, const QString& sql, const QVariantList& params);

private:
    void beginBatch();
    void commitBatch();

    QString dbPath_;
    QSqlDatabase db_;
    bool inBatch_ = false; // 当前是否有活跃的事务
    int pendingCount_ = 0;
    const int maxBatchSize_ = 100;      // 批大小阈值
    QAtomicInteger<qint64> nextRequestId_{0};  // requestId 自增
};
