#pragma once

#include <QWidget>
#include <QVariant>

#include "alarmsuppressor.h"

class QTableView;
class QPushButton;
class SqlRepository;
class AlarmTableModel;

// 告警中心：分级列表 + 同源抑制 + 确认/静音 + SQLite 缓存。
// 本地告警源（插件加载失败等）通过 reportAlarm() 上报；服务端 ALARM_LIST_* 预留。
class AlarmCenter : public QWidget {
    Q_OBJECT
public:
    explicit AlarmCenter(SqlRepository* repo, QWidget* parent = nullptr);

    // 加载历史告警（存储初始化后调用）
    void reload();

public slots:
    // 本地告警源统一入口：喂入一条告警事件，经同源抑制后入列表并落库。
    void reportAlarm(const QString& source, const QString& subject, quint32 code,
                     AlarmLevel level, const QString& message);

private slots:
    void onConfirm();
    void onMute();
    void onClearResolved();
    void onInjectTestAlarm();
    void onAlarmsLoaded(const QVariantList& rows);

private:
    AlarmRecord currentRowRecord(int row) const;

    SqlRepository* repo_ = nullptr;
    AlarmTableModel* model_ = nullptr;
    QTableView* view_ = nullptr;
    QPushButton* confirmBtn_ = nullptr;
    QPushButton* muteBtn_ = nullptr;
    QPushButton* clearBtn_ = nullptr;
    QPushButton* injectBtn_ = nullptr;
    AlarmSuppressor suppressor_;
    int testSeq_ = 0;  // 测试注入计数
};
