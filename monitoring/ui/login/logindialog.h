#pragma once

#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;
class AuthClient;
class GatewayClient;

// 简易登录框：HTTP 登录拿 JWT，成功后直接连 gate（AUTH_REQ），Online 后 accept 关闭。
class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(AuthClient* auth, GatewayClient* gateway, QWidget* parent = nullptr);

    QString token() const { return token_; }

private slots:
    void onLoginClicked();
    void onLoginSucceeded(const QString& token, const QString& uid);
    void onLoginFailed(const QString& error);
    void onConnected();
    void onKicked(const QString& reason);

private:
    void initUI();

    QLineEdit* userEdit_ = nullptr;
    QLineEdit* passEdit_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QPushButton* loginBtn_ = nullptr;

    AuthClient* auth_ = nullptr;
    GatewayClient* gateway_ = nullptr;
    QString token_;
};
