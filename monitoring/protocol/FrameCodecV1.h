#pragma once

#include "IProtocolCodec.h"

// V1 帧编解码插件（内置实现，对齐 server/common 的 protocol.h / codec.cpp）。
// 帧格式：length(4) + msg_type(2) + seq(4) + body，全部网络字节序（大端）。
//   length    = body 长度（不含 10 字节头），上限 1MB
//   msg_type  = 消息类型（0x8000 位表示响应）
//   seq       = 序列号（请求/响应匹配）
class FrameCodecV1 : public IProtocolCodec {
    Q_OBJECT
public:
    explicit FrameCodecV1(QObject* parent = nullptr);

    QString name() const override;
    QString version() const override;
    QByteArray encode(const QJsonObject& frame) override;
    QList<QJsonObject> feed(const QByteArray& bytes) override;
    void reset() override;

private:
    QByteArray buffer_;  // 未消费字节（半包缓存）
    bool error_ = false; // 协议错误（length 越界），需 reset 或断开连接
};
