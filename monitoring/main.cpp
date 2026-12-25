#include "mainwindow.h"

#include "authclient.h"
#include "gatewayclient.h"
#include "logindialog.h"
#include "logger.h"
#include "thememanager.h"

#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    logger::init();  // 初始化日志系统（spdlog + 接管 qDebug）

    //    AuthClient auth;
    //    auth.setBaseUrl(QStringLiteral("http://127.0.0.1:8080"));
    //    GatewayClient gateway(QStringLiteral("127.0.0.1"), 9000);

    //    LoginDialog login(&auth, &gateway);
    //    if (login.exec() != QDialog::Accepted) {
    //        return 0;
    //    }

    MainWindow w;
    w.show();
    return a.exec();
}
