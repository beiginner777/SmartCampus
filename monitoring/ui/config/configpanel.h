#pragma once

#include <QJsonObject>
#include <QWidget>

class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;
class QTextEdit;
class SqlRepository;
class ConfigFormBuilder;

// 配置面板：schema 驱动表单 + 版本时间线 + 快照 diff + 回滚 + 审计。
// 桌面监控端仅 admin 使用，无需角色门禁（登录层保证只有 admin 能进入）。
class ConfigPanel : public QWidget {
    Q_OBJECT
public:
    explicit ConfigPanel(SqlRepository* repo, QWidget* parent = nullptr);

    void reload();  // 加载快照 + 审计 + 最新配置

private slots:
    void onSubmit();
    void onRollback();
    void onSnapshotsLoaded(const QVariantList& rows);
    void onAuditLogsLoaded(const QVariantList& rows);

private:
    void commitConfig(const QJsonObject& newConfig, const QString& action, const QString& detail);
    QJsonObject mockSchema() const;
    QString nextVersion();
    bool showDiff(const QJsonObject& oldObj, const QJsonObject& newObj);
    void appendAuditRow(const QString& action, const QString& op, const QString& detail);

    SqlRepository* repo_ = nullptr;

    QLabel* versionLabel_ = nullptr;
    ConfigFormBuilder* form_ = nullptr;
    QPushButton* submitBtn_ = nullptr;
    QPushButton* rollbackBtn_ = nullptr;
    QListWidget* versionList_ = nullptr;
    QTextEdit* diffView_ = nullptr;
    QTableWidget* auditTable_ = nullptr;

    QJsonObject currentConfig_;        // 当前生效配置
    QList<QJsonObject> snapshotData_;  // 与 versionList_ 行一一对应的快照数据
    int versionCounter_ = 0;
};
