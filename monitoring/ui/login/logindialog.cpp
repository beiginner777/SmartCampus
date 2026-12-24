#include "logindialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "authclient.h"
#include "gatewayclient.h"

LoginDialog::LoginDialog(AuthClient* auth, GatewayClient* gateway, QWidget* parent)
    : QDialog(parent), auth_(auth), gateway_(gateway) {

    initUI();

    connect(loginBtn_, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    connect(passEdit_, &QLineEdit::returnPressed, this, &LoginDialog::onLoginClicked);

    connect(auth_, &AuthClient::loginSucceeded, this, &LoginDialog::onLoginSucceeded);
    connect(auth_, &AuthClient::loginFailed, this, &LoginDialog::onLoginFailed);
    connect(gateway_, &GatewayClient::connected, this, &LoginDialog::onConnected);
    connect(gateway_, &GatewayClient::kicked, this, &LoginDialog::onKicked);
    connect(gateway_, &GatewayClient::stateChanged, this, [this](GatewayClient::State s) {
        switch (s) {
        case GatewayClient::State::Connecting:
            statusLabel_->setText(QStringLiteral("连接 gate 中..."));
            break;
        case GatewayClient::State::Authenticating:
            statusLabel_->setText(QStringLiteral("鉴权中..."));
            break;
        case GatewayClient::State::Disconnected:
            statusLabel_->setText(QStringLiteral("连接断开，重连中..."));
            break;
        default:
            break;
        }
    });
}

void LoginDialog::onLoginClicked() {
    if (userEdit_->text().isEmpty() || passEdit_->text().isEmpty()) {
        statusLabel_->setText(QStringLiteral("请输入用户名和密码"));
        return;
    }
    loginBtn_->setEnabled(false);
    statusLabel_->setText(QStringLiteral("登录中..."));
    auth_->login(userEdit_->text(), passEdit_->text());
}

void LoginDialog::onLoginSucceeded(const QString& token, const QString& uid) {
    Q_UNUSED(uid)
    token_ = token;
    gateway_->start();
    gateway_->connectToServer(token);  // 连接 + 鉴权合成一步，状态变化由 stateChanged 通知
}

void LoginDialog::onLoginFailed(const QString& error) {
    statusLabel_->setText(error);
    loginBtn_->setEnabled(true);
}

void LoginDialog::onConnected() {
    accept();
}

void LoginDialog::onKicked(const QString& reason) {
    statusLabel_->setText(QStringLiteral("已被踢下线: %1").arg(reason));
    loginBtn_->setEnabled(true);
}

void LoginDialog::initUI()
{
    setWindowTitle(QStringLiteral("登录"));
    resize(300,250);

    auto* layout = new QVBoxLayout(this);

    layout->addWidget(new QLabel(QStringLiteral("用户名"), this));
    userEdit_ = new QLineEdit(this);
    layout->addWidget(userEdit_);

    layout->addWidget(new QLabel(QStringLiteral("密码"), this));
    passEdit_ = new QLineEdit(this);
    passEdit_->setEchoMode(QLineEdit::Password);
    layout->addWidget(passEdit_);

    statusLabel_ = new QLabel(this);
    statusLabel_->setWordWrap(true);
    layout->addWidget(statusLabel_);

    loginBtn_ = new QPushButton(QStringLiteral("登录"), this);
    layout->addWidget(loginBtn_);
}
