// mainwindow.cpp

#include "mainwindow.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QWidget>
#include <QSplitter>
#include <QCoreApplication>

#include "thememanager.h"
#include "debugger/protocoldebugger.h"
#include "pluginmanager.h"
#include "dashboard/monitordashboard.h"
#include "test/widgetstestpage.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    initUI();
    connect(nav_, &QListWidget::currentRowChanged, stack_, &QStackedWidget::setCurrentIndex);
}

MainWindow::~MainWindow() {
    delete pluginManager_;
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

    pluginManager_ = new PluginManager();
    pluginManager_->loadPlugins(QCoreApplication::applicationDirPath() + QStringLiteral("/../plugins"));

    addPanel("监控大屏", new MonitorDashboard(this));
    addPanel("协议调试", new ProtocolDebugger(pluginManager_, this));
    addPanel("模拟学生", nullptr);
    addPanel("配置面板", nullptr);
    addPanel("告警", nullptr);
    addPanel("轨迹回放", nullptr);
    addPanel("设置", nullptr);
    addPanel("组件测试",new WidgetsTestPage(this));

    nav_->setCurrentRow(0);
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
