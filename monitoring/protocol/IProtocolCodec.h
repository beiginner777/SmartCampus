#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

// 协议编解码插件接口（协议无关）。
// 新增协议只需实现本接口并放入插件目录，主框架不变（多协议扩展点）。
//
// frame 约定：消息体是统一的 QJsonObject，字段由具体协议决定，通用约定：
//   { "length": int, "msg_type": int, "seq": int, "body": string }
class IProtocolCodec : public QObject {
    Q_OBJECT
public:
    explicit IProtocolCodec(QObject* parent = nullptr) : QObject(parent) {}
    ~IProtocolCodec() override = default;

    virtual QString name() const = 0;    // 如 "FrameCodecV1"
    virtual QString version() const = 0; // 如 "1.0"

    // 将一帧编码为字节流（由具体协议决定组帧方式）
    virtual QByteArray encode(const QJsonObject& frame) = 0;

    // 喂入字节流，切出完整帧（处理半包/粘包），返回本次解析出的全部帧
    virtual QList<QJsonObject> feed(const QByteArray& bytes) = 0;

    // 清空内部缓冲与错误状态（重连/切换协议时调用）
    virtual void reset() = 0;

signals:
    void frameDecoded(const QJsonObject& frame);
    void error(const QString& reason);
};

// 插件接口 ID（QPluginLoader 加载用）
#define IProtocolCodec_iid "com.monitoring.IProtocolCodec/1.0"
Q_DECLARE_INTERFACE(IProtocolCodec, IProtocolCodec_iid)
