#pragma once

#include <QJsonObject>
#include <QString>

#include "backoff.h"
#include "baseworker.h"

class QTcpSocket;
class QTimer;
class FrameCodecV1;

// TCP 长连接客户端：连接 gate + AUTH_REQ 鉴权 + 心跳 + 断线重连。
// 继承 BaseWorker，socket/定时器都在独立线程里。
class GatewayClient : public BaseWorker {
    Q_OBJECT
public:
    enum class State {
        Disconnected,
        Connecting,
        Authenticating,
        Subscribing,
        Online,
    };
    Q_ENUM(State)

    explicit GatewayClient(const QString& host, quint16 port);
    ~GatewayClient() override;

    void connectToServer(const QString& token);  // 连接 + 鉴权（合成一步）
    void disconnectFromServer();                 // 断开（不重连）
    void subscribeMonitor();                     // 订阅监控指标（MONITOR_SUB_REQ）

    State state() const { return state_; }

signals:
    void stateChanged(GatewayClient::State state);
    void connected();
    void disconnected();
    void frameReceived(quint16 msgType, const QJsonObject& body);
    void kicked(const QString& reason);
    void monitorData(const QJsonObject& data);  // 收到监控指标推送

protected:
    void onStarted() override;  // 线程内创建 socket/codec/定时器

private slots:
    void doConnect(const QString& token);
    void doDisconnect();
    void onSocketConnected();
    void onSocketDisconnected();
    void onReadyRead();
    void onReconnectTimer();
    void sendHeartbeat();
    void doSubscribeMonitor();

private:
    void setState(State s);
    void handleFrame(const QJsonObject& frame);
    void sendAuthReq();
    void scheduleReconnect();

    QString host_;
    quint16 port_;
    QString token_;
    State state_ = State::Disconnected;
    bool autoReconnect_ = true;

    QTcpSocket* socket_ = nullptr;
    FrameCodecV1* codec_ = nullptr;
    QTimer* heartbeatTimer_ = nullptr;
    QTimer* reconnectTimer_ = nullptr;
    Backoff backoff_;
    qint64 lastReceivedMs_ = 0;

    static constexpr int kHeartbeatIntervalMs = 30000;  // 30s 发一次心跳
    static constexpr int kHeartbeatTimeoutMs = 90000;   // 90s 无帧判死（服务端 90s 踢人）
};

Q_DECLARE_METATYPE(GatewayClient::State)
