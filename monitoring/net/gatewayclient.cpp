#include "gatewayclient.h"

#include <QAbstractSocket>
#include <QDateTime>
#include <QJsonDocument>
#include <QTcpSocket>
#include <QTimer>

#include "FrameCodecV1.h"
#include "protocol.h"

GatewayClient::GatewayClient(const QString& host, quint16 port)
    : host_(host), port_(port) {
    qRegisterMetaType<GatewayClient::State>("GatewayClient::State");
}

GatewayClient::~GatewayClient() {
    stop();
}

void GatewayClient::connectToServer(const QString& token) {
    QMetaObject::invokeMethod(this, "doConnect", Qt::QueuedConnection,
                              Q_ARG(QString, token));
}

void GatewayClient::disconnectFromServer() {
    QMetaObject::invokeMethod(this, "doDisconnect", Qt::QueuedConnection);
}

void GatewayClient::subscribeMonitor() {
    QMetaObject::invokeMethod(this, "doSubscribeMonitor", Qt::QueuedConnection);
}

void GatewayClient::doSubscribeMonitor() {
    QJsonObject frame;
    frame.insert(QStringLiteral("msg_type"), int(net::kMonitorSubReq));
    frame.insert(QStringLiteral("seq"), 0);
    frame.insert(QStringLiteral("body"), QStringLiteral("{}"));
    socket_->write(codec_->encode(frame));
}

void GatewayClient::onStarted() {
    socket_ = new QTcpSocket(this);
    codec_ = new FrameCodecV1(this);

    heartbeatTimer_ = new QTimer(this);
    heartbeatTimer_->setInterval(kHeartbeatIntervalMs);
    connect(heartbeatTimer_, &QTimer::timeout, this, &GatewayClient::sendHeartbeat);

    reconnectTimer_ = new QTimer(this);
    reconnectTimer_->setSingleShot(true);
    connect(reconnectTimer_, &QTimer::timeout, this, &GatewayClient::onReconnectTimer);

    connect(socket_, &QTcpSocket::connected, this, &GatewayClient::onSocketConnected);
    connect(socket_, &QTcpSocket::disconnected, this, &GatewayClient::onSocketDisconnected);
    connect(socket_, &QTcpSocket::readyRead, this, &GatewayClient::onReadyRead);
    connect(codec_, &FrameCodecV1::frameDecoded, this, &GatewayClient::handleFrame);
}

void GatewayClient::doConnect(const QString& token) {
    autoReconnect_ = true;
    if (!token.isEmpty()) {
        token_ = token;
    }
    if (socket_->state() == QAbstractSocket::ConnectedState) {
        if (!token_.isEmpty()) {
            sendAuthReq();
        }
        return;
    }
    setState(State::Connecting);
    socket_->connectToHost(host_, port_);
}

void GatewayClient::doDisconnect() {
    autoReconnect_ = false;
    reconnectTimer_->stop();
    heartbeatTimer_->stop();
    socket_->disconnectFromHost();
}

void GatewayClient::onSocketConnected() {
    if (!token_.isEmpty()) {
        sendAuthReq();
    }
}

void GatewayClient::onSocketDisconnected() {
    heartbeatTimer_->stop();
    reconnectTimer_->stop();
    setState(State::Disconnected);
    emit disconnected();
    if (autoReconnect_) {
        scheduleReconnect();
    }
}

void GatewayClient::onReadyRead() {
    codec_->feed(socket_->readAll());
}

void GatewayClient::onReconnectTimer() {
    doConnect(QString());  // 复用 token_
}

void GatewayClient::sendHeartbeat() {
    QJsonObject frame;
    frame.insert(QStringLiteral("msg_type"), int(net::kHeartbeatReq));
    frame.insert(QStringLiteral("seq"), 0);
    frame.insert(QStringLiteral("body"), QStringLiteral("{}"));
    socket_->write(codec_->encode(frame));

    // 90s 无任何帧 → 判死，强制断开触发重连
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (lastReceivedMs_ > 0 && now - lastReceivedMs_ > kHeartbeatTimeoutMs) {
        socket_->abort();
    }
}

void GatewayClient::setState(State s) {
    if (state_ == s) {
        return;
    }
    state_ = s;
    emit stateChanged(s);
}

void GatewayClient::handleFrame(const QJsonObject& frame) {
    lastReceivedMs_ = QDateTime::currentMSecsSinceEpoch();
    const quint16 msgType = quint16(frame.value(QStringLiteral("msg_type")).toInt());
    const QJsonObject body = QJsonDocument::fromJson(
        frame.value(QStringLiteral("body")).toString().toUtf8()).object();

    switch (msgType) {
    case net::kAuthResp:
        if (body.value(QStringLiteral("code")).toInt() == 0) {
            backoff_.reset();
            setState(State::Online);
            emit connected();
            heartbeatTimer_->start();
        }
        break;
    case net::kHeartbeatResp:
        break;
    case net::kMonitorDataResp:
        emit monitorData(body);
        break;
    case net::kKickNotify:
        emit kicked(body.value(QStringLiteral("reason")).toString());
        doDisconnect();
        break;
    default:
        emit frameReceived(msgType, body);
        break;
    }
}

void GatewayClient::sendAuthReq() {
    setState(State::Authenticating);
    QJsonObject body;
    body.insert(QStringLiteral("token"), token_);
    QJsonObject frame;
    frame.insert(QStringLiteral("msg_type"), int(net::kAuthReq));
    frame.insert(QStringLiteral("seq"), 0);
    frame.insert(QStringLiteral("body"), QString::fromUtf8(QJsonDocument(body).toJson(QJsonDocument::Compact)));
    socket_->write(codec_->encode(frame));
}

void GatewayClient::scheduleReconnect() {
    reconnectTimer_->start(backoff_.nextDelayMs());
}
