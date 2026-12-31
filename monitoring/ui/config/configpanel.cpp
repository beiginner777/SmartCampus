#include "configpanel.h"

#include <QAbstractItemView>
#include <QDateTime>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QVariant>

#include "configformbuilder.h"
#include "jsondiff.h"
#include "sqlrepository.h"

namespace {

QString valueToString(const QJsonValue& v) {
    if (v.isNull()) {
        return QStringLiteral("(空)");
    }
    if (v.isBool()) {
        return v.toBool() ? QStringLiteral("true") : QStringLiteral("false");
    }
    if (v.isDouble()) {
        return QString::number(v.toDouble());
    }
    if (v.isString()) {
        return v.toString();
    }
    return QString::fromUtf8(QJsonDocument(v.toObject()).toJson(QJsonDocument::Compact));
}

}  // namespace

ConfigPanel::ConfigPanel(SqlRepository* repo, QWidget* parent)
    : QWidget(parent), repo_(repo) {
    versionLabel_ = new QLabel(QStringLiteral("当前版本: -"), this);

    auto* header = new QHBoxLayout();
    header->addStretch();
    header->addWidget(versionLabel_);

    form_ = new ConfigFormBuilder(this); // 配置面板（QWidget）
    form_->build(mockSchema()); // mock数据，等待从服务端加载真实的配置

    submitBtn_ = new QPushButton(QStringLiteral("提交更新"), this);
    rollbackBtn_ = new QPushButton(QStringLiteral("回滚到选中版本"), this);
    connect(submitBtn_, &QPushButton::clicked, this, &ConfigPanel::onSubmit);
    connect(rollbackBtn_, &QPushButton::clicked, this, &ConfigPanel::onRollback);

    auto* btns = new QHBoxLayout();
    btns->addWidget(submitBtn_);
    btns->addWidget(rollbackBtn_);
    btns->addStretch();

    // 版本历史 + diff
    versionList_ = new QListWidget(this);
    diffView_ = new QTextEdit(this);
    diffView_->setReadOnly(true);
    auto* versionTab = new QWidget(this);
    auto* versionLayout = new QVBoxLayout(versionTab);
    versionLayout->addWidget(new QLabel(QStringLiteral("版本时间线（点击选中用于回滚）"), versionTab));
    versionLayout->addWidget(versionList_, 1);
    versionLayout->addWidget(new QLabel(QStringLiteral("快照 diff"), versionTab));
    versionLayout->addWidget(diffView_, 1);

    // 审计
    auditTable_ = new QTableWidget(0, 4, this);
    auditTable_->setHorizontalHeaderLabels(
        {QStringLiteral("时间"), QStringLiteral("动作"), QStringLiteral("操作者"), QStringLiteral("详情")});
    auditTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    auditTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    auditTable_->horizontalHeader()->setStretchLastSection(true);

    auto* tabs = new QTabWidget(this);
    tabs->addTab(versionTab, QStringLiteral("版本历史"));
    tabs->addTab(auditTable_, QStringLiteral("审计"));

    auto* root = new QVBoxLayout(this);
    root->addLayout(header);
    root->addWidget(form_);
    root->addLayout(btns);
    root->addWidget(tabs, 1);

    connect(repo_, &SqlRepository::configSnapshotsLoaded, this, &ConfigPanel::onSnapshotsLoaded);
    connect(repo_, &SqlRepository::auditLogsLoaded, this, &ConfigPanel::onAuditLogsLoaded);
}

void ConfigPanel::reload() {
    repo_->queryConfigSnapshots();
    repo_->queryAuditLogs();
}

void ConfigPanel::onSubmit() {
    commitConfig(form_->values(), QStringLiteral("submit"), QStringLiteral("更新配置"));
}

void ConfigPanel::onRollback() {
    const int row = versionList_->currentRow();
    if (row < 0 || row >= snapshotData_.size()) {
        return;
    }
    const QString from = versionList_->item(row)->text();
    commitConfig(snapshotData_.at(row), QStringLiteral("rollback"),
                 QStringLiteral("回滚到 %1").arg(from));
}

void ConfigPanel::commitConfig(const QJsonObject& newConfig, const QString& action,
                               const QString& detail) {
    const QJsonObject oldConfig = currentConfig_;
    if (!showDiff(oldConfig, newConfig)) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("配置没有变更，无需提交"));
        return;
    }

    const QString version = nextVersion();
    repo_->saveConfigSnapshot(version, QJsonDocument(newConfig).toJson(QJsonDocument::Compact));
    repo_->insertAuditLog(action, QStringLiteral("admin"), detail);
    appendAuditRow(action, QStringLiteral("admin"), detail);

    currentConfig_ = newConfig;
    versionLabel_->setText(QStringLiteral("当前版本: %1").arg(version));
    form_->setValues(newConfig);
    versionList_->addItem(version);
    snapshotData_.append(newConfig);
}

QJsonObject ConfigPanel::mockSchema() const {
    // 本地 mock schema：登录/服务端 CONFIG_SCHEMA_RESP 未定，先用硬编码 schema 跑通动态渲染。
    auto field = [](const QString& name, const QString& type, const QString& label,
                    const QJsonValue& min, const QJsonValue& max, const QJsonValue& def) {
        QJsonObject f;
        f.insert(QStringLiteral("name"), name);
        f.insert(QStringLiteral("type"), type);
        f.insert(QStringLiteral("label"), label);
        if (!min.isNull()) {
            f.insert(QStringLiteral("min"), min);
        }
        if (!max.isNull()) {
            f.insert(QStringLiteral("max"), max);
        }
        f.insert(QStringLiteral("default"), def);
        return f;
    };

    QJsonArray fields;
    fields.append(field(QStringLiteral("fence_radius"), QStringLiteral("int"),
                        QStringLiteral("围栏半径(m)"), 50, 500, 100));
    fields.append(field(QStringLiteral("token_ttl"), QStringLiteral("int"),
                        QStringLiteral("口令时效(s)"), 300, 86400, 3600));
    fields.append(field(QStringLiteral("risk_threshold"), QStringLiteral("double"),
                        QStringLiteral("风控阈值"), 0.1, 1.0, 0.7));
    fields.append(field(QStringLiteral("degrade_switch"), QStringLiteral("bool"),
                        QStringLiteral("降频开关"), QJsonValue(), QJsonValue(), true));
    fields.append(field(QStringLiteral("gray_ratio"), QStringLiteral("int"),
                        QStringLiteral("灰度比例(%)"), 0, 100, 0));

    QJsonObject schema;
    schema.insert(QStringLiteral("fields"), fields);
    return schema;
}

QString ConfigPanel::nextVersion() {
    ++versionCounter_;
    return QStringLiteral("v%1").arg(versionCounter_);
}

bool ConfigPanel::showDiff(const QJsonObject& oldObj, const QJsonObject& newObj) {
    const QList<JsonDiffEntry> entries = jsonDiff(oldObj, newObj);
    if (entries.isEmpty()) {
        diffView_->setHtml(QStringLiteral("<span>无变化</span>"));
        return false;
    }
    QString html;
    for (const JsonDiffEntry& e : entries) {
        switch (e.kind) {
        case JsonDiffEntry::Kind::Added:
            html += QStringLiteral("<div style='color:#7cd87c'>[增] %1 = %2</div>")
                        .arg(e.path.toHtmlEscaped(), valueToString(e.newValue).toHtmlEscaped());
            break;
        case JsonDiffEntry::Kind::Removed:
            html += QStringLiteral("<div style='color:#ff5c5c'>[删] %1 = %2</div>")
                        .arg(e.path.toHtmlEscaped(), valueToString(e.oldValue).toHtmlEscaped());
            break;
        case JsonDiffEntry::Kind::Changed:
            html += QStringLiteral("<div style='color:#ffca5c'>[改] %1: %2 → %3</div>")
                        .arg(e.path.toHtmlEscaped(),
                             valueToString(e.oldValue).toHtmlEscaped(),
                             valueToString(e.newValue).toHtmlEscaped());
            break;
        }
    }
    diffView_->setHtml(html);
    return true;
}

void ConfigPanel::appendAuditRow(const QString& action, const QString& op, const QString& detail) {
    auditTable_->insertRow(0);
    auditTable_->setItem(0, 0, new QTableWidgetItem(
        QDateTime::currentDateTime().toString(QStringLiteral("MM-dd HH:mm:ss"))));
    auditTable_->setItem(0, 1, new QTableWidgetItem(action));
    auditTable_->setItem(0, 2, new QTableWidgetItem(op));
    auditTable_->setItem(0, 3, new QTableWidgetItem(detail));
}

void ConfigPanel::onSnapshotsLoaded(const QVariantList& rows) {
    versionList_->clear();
    snapshotData_.clear();
    for (const QVariant& v : rows) {
        const QVariantMap m = v.toMap();
        const QString version = m.value(QStringLiteral("version")).toString();
        const QJsonObject data =
            QJsonDocument::fromJson(m.value(QStringLiteral("data")).toString().toUtf8()).object();
        versionList_->addItem(version);
        snapshotData_.append(data);
    }
    versionCounter_ = snapshotData_.size();
    if (!snapshotData_.isEmpty()) {
        currentConfig_ = snapshotData_.last();
        form_->setValues(currentConfig_);
        versionLabel_->setText(QStringLiteral("当前版本: %1").arg(versionList_->item(versionList_->count() - 1)->text()));
    } else {
        currentConfig_ = form_->values();
        versionLabel_->setText(QStringLiteral("当前版本: -"));
    }
}

void ConfigPanel::onAuditLogsLoaded(const QVariantList& rows) {
    auditTable_->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const QVariantMap m = rows.at(i).toMap();
        auditTable_->setItem(i, 0, new QTableWidgetItem(
            QDateTime::fromMSecsSinceEpoch(m.value(QStringLiteral("ts")).toLongLong())
                .toString(QStringLiteral("MM-dd HH:mm:ss"))));
        auditTable_->setItem(i, 1, new QTableWidgetItem(m.value(QStringLiteral("action")).toString()));
        auditTable_->setItem(i, 2, new QTableWidgetItem(m.value(QStringLiteral("operator")).toString()));
        auditTable_->setItem(i, 3, new QTableWidgetItem(m.value(QStringLiteral("detail")).toString()));
    }
}
