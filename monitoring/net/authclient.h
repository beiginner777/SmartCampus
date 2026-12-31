#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

// HTTP 登录客户端：POST /login 拿 JWT。登录/注册走 HTTP（AuthServer），长连接才走 TCP。
class AuthClient : public QObject {
    Q_OBJECT
public:
    explicit AuthClient(QObject* parent = nullptr);

    void setBaseUrl(const QString& url);  // 如 "http://127.0.0.1:8080"
    void login(const QString& username, const QString& password);

signals:
    void loginSucceeded(const QString& token, const QString& uid);
    void loginFailed(const QString& error);

private:
    QNetworkAccessManager nam_;
    QString baseUrl_;
};
