#pragma once

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QVariantList>

#include "storageworker.h"

// 领域数据访问层（DAO）：组合持有 StorageWorker，把通用读写翻译成类型化业务方法。
// 所有具体 SQL、表结构都在这一层，调用方不碰 SQL、不碰 requestId、不碰线程。
//
// 注意：下面两个表（protocol_log / config_snapshot）是演示用的占位，具体表/字段随业务定。
// 结果暂用 QVariantList（每行一个 QVariantMap）占位，等业务类型定了再换成 QList<具体类型> + qRegisterMetaType。
class SqlRepository : public QObject {
    Q_OBJECT
public:
    explicit SqlRepository(StorageWorker* storage, QObject* parent = nullptr);

    void createSchema();  // 建表（内部 submit，需在 worker 初始化后调用）
    void flush();         // 提交当前批（转发 storage_->flush），即使是没有手动flush，StorageWorker在积累到一定次数的sql语句也会自动提交

    // 写
    void insertProtocolLog(quint16 msgType, const QString& body);
    void saveConfigSnapshot(const QString& version, const QByteArray& json);

    // 读
    void queryProtocolLogs(int limit = 100);

signals:
    void protocolLogsLoaded(const QVariantList& rows);  // 每行一个 QVariantMap

private slots:
    void onQueryResult(qint64 requestId, const QVariantList& rows);
    void onQueryError(qint64 requestId, const QString& error);

private:
    enum class QueryType { ProtocolLogs };
    StorageWorker* storage_;
    QHash<qint64, QueryType> pending_;  // requestId → 查询类型，路由用
};
