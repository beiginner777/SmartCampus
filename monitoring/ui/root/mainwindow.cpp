// mainwindow.cpp

#include "mainwindow.h"
#include <QCoreApplication>
#include <QDebug>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QSplitter>
#include <QStackedWidget>
#include <QWidget>

#include "thememanager.h"
#include "debugger/protocoldebugger.h"
#include "pluginmanager.h"
#include "dashboard/monitordashboard.h"
#include "test/widgetstestpage.h"
#include "alarm/alarmcenter.h"
#include "alarmtypes.h"
#include "config/configpanel.h"
#include "sqlrepository.h"
#include "storageworker.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    storage_ = new StorageWorker(QStringLiteral("monitoring.db"));
    repo_ = new SqlRepository(storage_);
    pluginManager_ = new PluginManager();

    initUI();

    connect(storage_, &StorageWorker::initialized, this, &MainWindow::onStorageInitialized);
    storage_->start();

    pluginManager_->loadPlugins(QCoreApplication::applicationDirPath() + QStringLiteral("/../plugins"));
}

MainWindow::~MainWindow() {
    delete pluginManager_;
    delete storage_;  // 也会删除子对象 repo_
}

void MainWindow::initUI() {
    ThemeManager::apply(ThemeManager::Theme::Dark);

    setWindowTitle("QtMonitor · 监控端");
    setMinimumSize(650, 500);
    resize(1280, 800);

    // 设置布局
    auto* central = new QWidget(this);
    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 创建控件
    splitter_ = new QSplitter(Qt::Horizontal, central);
    nav_ = new QListWidget(central);
    stack_ = new QStackedWidget(central);

    // 添加控件
    root->addWidget(splitter_);
    splitter_->addWidget(nav_);
    splitter_->addWidget(stack_);

    // 设置控件大小范围
    nav_->setMinimumWidth(150);
    nav_->setMaximumWidth(350);

    // 防止控件不可见
    splitter_->setChildrenCollapsible(false);

    setCentralWidget(central);

    connect(nav_, &QListWidget::currentRowChanged, stack_, &QStackedWidget::setCurrentIndex);

    addPanel("监控大屏", new MonitorDashboard(this));
    addPanel("协议调试", new ProtocolDebugger(pluginManager_, this));
    addPanel("模拟学生", nullptr);

    configPanel_ = new ConfigPanel(repo_, this);
    addPanel("配置面板", configPanel_);

    alarmCenter_ = new AlarmCenter(repo_, this);
    addPanel("告警", alarmCenter_);

    addPanel("轨迹回放", nullptr);
    addPanel("设置", nullptr);
    addPanel("组件测试", new WidgetsTestPage(this));

    nav_->setCurrentRow(0);

    connect(pluginManager_, &PluginManager::pluginLoadFailed, this, &MainWindow::onPluginLoadFailed);
}

void MainWindow::onStorageInitialized(bool ok, const QString& error) {
    if (!ok) {
        qWarning() << "存储初始化失败:" << error;
        return;
    }
    repo_->createSchema();
    repo_->flush();
    if (alarmCenter_) {
        alarmCenter_->reload();
    }
    if (configPanel_) {
        configPanel_->reload();
    }
}

void MainWindow::onPluginLoadFailed(const QString& fileName, const QString& error) {
    if (!alarmCenter_) {
        return;
    }
    alarmCenter_->reportAlarm(QStringLiteral("plugin"), fileName, 0,
                              AlarmLevel::Critical,
                              QStringLiteral("插件加载失败: %1").arg(error));
}

void MainWindow::addPanel(const QString& name, QWidget* w) {
    if (!w) {
        auto* lbl = new QLabel(name + "（占位）", this);
        lbl->setAlignment(Qt::AlignCenter);
        w = lbl;
    }
    QListWidgetItem* item = new QListWidgetItem(name);
    QFont font;
    font.setPointSize(9);
    item->setFont(font);
    nav_->addItem(item);
    stack_->addWidget(w);
}
