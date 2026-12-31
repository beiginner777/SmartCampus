#include "authclient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

AuthClient::AuthClient(QObject* parent) : QObject(parent) {}

void AuthClient::setBaseUrl(const QString& url) {
    baseUrl_ = url;
}

void AuthClient::login(const QString& username, const QString& password) {
    QNetworkRequest req(QUrl(baseUrl_ + QStringLiteral("/login")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    QJsonObject body;
    body.insert(QStringLiteral("username"), username);
    body.insert(QStringLiteral("password"), password);

    QNetworkReply* reply = nam_.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit loginFailed(reply->errorString());
            return;
        }
        const QJsonObject obj = QJsonDocument::fromJson(reply->readAll()).object();
        if (obj.value(QStringLiteral("code")).toInt() != 0) {
            emit loginFailed(QStringLiteral("登录失败 code=%1").arg(obj.value(QStringLiteral("code")).toInt()));
            return;
        }
        emit loginSucceeded(obj.value(QStringLiteral("token")).toString(),
                            obj.value(QStringLiteral("uid")).toString());
    });
}
