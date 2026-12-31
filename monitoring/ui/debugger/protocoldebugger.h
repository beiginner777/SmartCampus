#pragma once

#include <QWidget>

class QTcpSocket;
class QComboBox;
class QLineEdit;
class QPushButton;
class QPlainTextEdit;
class QTextEdit;
class QListWidget;
class QLabel;
class QTabWidget;
class IProtocolCodec;
class PluginManager;

// 协议调试器：raw socket + 插件下拉 + 十六进制/JSON 双视图 + 历史重放 + 错误码字典。
class ProtocolDebugger : public QWidget {
    Q_OBJECT
public:
    explicit ProtocolDebugger(PluginManager* pluginManager, QWidget* parent = nullptr);

private slots:
    void onConnect();
    void onDisconnect();
    void onSend();
    void onReadyRead();
    void onReplayFrame(int row);
    void onClear();

private:
    IProtocolCodec* currentCodec() const;
    void appendHex(const QByteArray& bytes);

    PluginManager* pluginManager_;
    QTcpSocket* socket_ = nullptr;

    QLineEdit* hostEdit_ = nullptr;
    QLineEdit* portEdit_ = nullptr;
    QPushButton* connectBtn_ = nullptr;
    QPushButton* disconnectBtn_ = nullptr;
    QComboBox* codecCombo_ = nullptr;

    QLineEdit* msgTypeEdit_ = nullptr;
    QLineEdit* seqEdit_ = nullptr;
    QPlainTextEdit* bodyEdit_ = nullptr;
    QPushButton* sendBtn_ = nullptr;

    QTabWidget* receiveTabs_ = nullptr;
    QTextEdit* jsonView_ = nullptr; // 保存接收消息的json格式
    QTextEdit* hexView_ = nullptr; // 保存发送/接收消息的十六进制格式

    QPushButton* clearBtn_ = nullptr;
    QListWidget* historyList_ = nullptr; // 发送消息缩略图
    QList<QByteArray> historyBytes_;  // 发送帧原始字节，用于重放
};
