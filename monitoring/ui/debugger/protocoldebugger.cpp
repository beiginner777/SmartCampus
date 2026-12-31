#include "protocoldebugger.h"

#include <QComboBox>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTcpSocket>
#include <QTextEdit>
#include <QTime>
#include <QVBoxLayout>
#include <QStyleFactory>

#include "IProtocolCodec.h"
#include "pluginmanager.h"

ProtocolDebugger::ProtocolDebugger(PluginManager* pluginManager, QWidget* parent)
    : QWidget(parent), pluginManager_(pluginManager) {
    socket_ = new QTcpSocket(this);
    connect(socket_, &QTcpSocket::readyRead, this, &ProtocolDebugger::onReadyRead);

    auto* root = new QVBoxLayout(this);

    // 连接行
    auto* connRow = new QHBoxLayout();
    hostEdit_ = new QLineEdit(QStringLiteral("127.0.0.1"), this);
    portEdit_ = new QLineEdit(QStringLiteral("9000"), this);
    connectBtn_ = new QPushButton(QStringLiteral("连接"), this);
    disconnectBtn_ = new QPushButton(QStringLiteral("断开"), this);
    connect(connectBtn_, &QPushButton::clicked, this, &ProtocolDebugger::onConnect);
    connect(disconnectBtn_, &QPushButton::clicked, this, &ProtocolDebugger::onDisconnect);
    connRow->addWidget(new QLabel(QStringLiteral("地址"), this));
    connRow->addWidget(hostEdit_);
    connRow->addWidget(new QLabel(QStringLiteral("端口"), this));
    connRow->addWidget(portEdit_);
    connRow->addWidget(connectBtn_);
    connRow->addWidget(disconnectBtn_);

    codecCombo_ = new QComboBox(this);
    for (IProtocolCodec* c : pluginManager_->codecs()) {
        codecCombo_->addItem(c->name());
    }
    connRow->addWidget(new QLabel(QStringLiteral("协议"), this));
    connRow->addWidget(codecCombo_);
    connRow->addStretch();
    root->addLayout(connRow);

    // 发送行
    auto* sendRow = new QHBoxLayout();
    msgTypeEdit_ = new QLineEdit(QStringLiteral("0006"), this);
    seqEdit_ = new QLineEdit(QStringLiteral("0"), this);
    bodyEdit_ = new QPlainTextEdit(QStringLiteral("{}"), this);
    bodyEdit_->setFixedHeight(90);
    sendBtn_ = new QPushButton(QStringLiteral("发送"), this);
    connect(sendBtn_, &QPushButton::clicked, this, &ProtocolDebugger::onSend);
    sendRow->addWidget(new QLabel(QStringLiteral("msg_type(hex)"), this));
    sendRow->addWidget(msgTypeEdit_);
    sendRow->addWidget(new QLabel(QStringLiteral("seq"), this));
    sendRow->addWidget(seqEdit_);
    sendRow->addWidget(bodyEdit_, 1);
    sendRow->addWidget(sendBtn_);
    root->addLayout(sendRow);

    // 接收区 header + 清空按钮
    auto* receiveHeader = new QHBoxLayout();
    receiveHeader->addWidget(new QLabel(QStringLiteral("接收"), this));
    receiveHeader->addStretch();
    clearBtn_ = new QPushButton(QStringLiteral("清空"), this);
    connect(clearBtn_, &QPushButton::clicked, this, &ProtocolDebugger::onClear);
    receiveHeader->addWidget(clearBtn_);
    root->addLayout(receiveHeader);

    // 接收双视图
    receiveTabs_ = new QTabWidget(this);
    jsonView_ = new QTextEdit(this);
    jsonView_->setReadOnly(true);
    hexView_ = new QTextEdit(this);
    hexView_->setReadOnly(true);
    receiveTabs_->addTab(jsonView_, QStringLiteral("JSON"));
    receiveTabs_->addTab(hexView_, QStringLiteral("十六进制"));
    receiveTabs_->setStyle(QStyleFactory::create("Fusion"));
    root->addWidget(receiveTabs_, 1);

    // 历史帧 + 错误码字典
    historyList_ = new QListWidget(this);
    connect(historyList_, &QListWidget::currentRowChanged, this, &ProtocolDebugger::onReplayFrame);
    root->addWidget(new QLabel(QStringLiteral("历史帧（点击重放）"), this));
    root->addWidget(historyList_);

    root->addWidget(new QLabel(
        QStringLiteral("错误码: 0=成功 1=参数错误 2=用户名已存在 3=密码错误 4=未登录 5=数据库错误 6=无效token/未知消息类型"),
        this));

    // 大字体（用 QSS 覆盖全局 QSS 的 font-size:13px【setFont 会被全局 QSS 覆盖】）
    setStyleSheet(QStringLiteral("QWidget { font-size: 24px; }"));
}

IProtocolCodec* ProtocolDebugger::currentCodec() const {
    return pluginManager_->codecByName(codecCombo_->currentText());
}

void ProtocolDebugger::onConnect() {
    socket_->connectToHost(hostEdit_->text(), portEdit_->text().toUShort());
}

void ProtocolDebugger::onDisconnect() {
    socket_->disconnectFromHost();
}

void ProtocolDebugger::onSend() {
    IProtocolCodec* codec = currentCodec();
    if (!codec || socket_->state() != QAbstractSocket::ConnectedState) {
        return;
    }

    QJsonObject frame;
    frame.insert(QStringLiteral("msg_type"), msgTypeEdit_->text().toInt(nullptr, 16));
    frame.insert(QStringLiteral("seq"), seqEdit_->text().toInt());
    frame.insert(QStringLiteral("body"), bodyEdit_->toPlainText());

    const QByteArray bytes = codec->encode(frame);
    socket_->write(bytes);

    const int frameNo = historyBytes_.size() + 1;
    historyBytes_.append(bytes);
    auto* item = new QListWidgetItem(QStringLiteral("#%1 0x%2 seq=%3")
                                         .arg(frameNo)
                                         .arg(msgTypeEdit_->text())
                                         .arg(seqEdit_->text()));
    item->setData(Qt::UserRole, historyBytes_.size() - 1);  // 存 historyBytes_ 索引
    historyList_->addItem(item);
    appendHex(bytes);
}

void ProtocolDebugger::onReadyRead() {
    IProtocolCodec* codec = currentCodec();
    if (!codec) {
        return;
    }
    const QByteArray bytes = socket_->readAll();
    appendHex(bytes);

    const QList<QJsonObject> frames = codec->feed(bytes);
    for (const QJsonObject& frame : frames) {
        QJsonObject display;
        display.insert(QStringLiteral("msg_type"),
                       QStringLiteral("0x%1").arg(frame.value(QStringLiteral("msg_type")).toInt(), 4, 16, QLatin1Char('0')));
        display.insert(QStringLiteral("seq"), frame.value(QStringLiteral("seq")).toInt());
        const QJsonObject bodyObj = QJsonDocument::fromJson(
            frame.value(QStringLiteral("body")).toString().toUtf8()).object();
        display.insert(QStringLiteral("body"), bodyObj);
        jsonView_->append(QString::fromUtf8(QJsonDocument(display).toJson(QJsonDocument::Indented)));
    }
}

void ProtocolDebugger::onReplayFrame(int row) {
    QListWidgetItem* item = historyList_->item(row);
    if (!item) {
        return;
    }
    const QVariant idx = item->data(Qt::UserRole);
    if (!idx.isValid()) {
        return;  // "回放成功" 等非帧项
    }
    const int index = idx.toInt();
    if (index < 0 || index >= historyBytes_.size()) {
        return;
    }
    socket_->write(historyBytes_.at(index));
    appendHex(historyBytes_.at(index));
    historyList_->addItem(QStringLiteral("【%1】回放成功").arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))));
}

void ProtocolDebugger::onClear() {
    jsonView_->clear();
    hexView_->clear();
}

void ProtocolDebugger::appendHex(const QByteArray& bytes) {
    QString hex;
    for (unsigned char c : bytes) {
        hex += QStringLiteral("%1 ").arg(c, 2, 16, QLatin1Char('0'));
    }
    hexView_->append(hex);
}
