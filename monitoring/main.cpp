#include "mainwindow.h"

#include "logger.h"
#include "thememanager.h"

#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    logger::init();  // 初始化日志系统（spdlog + 接管 qDebug）
    MainWindow w;
    w.show();
    return a.exec();
}
