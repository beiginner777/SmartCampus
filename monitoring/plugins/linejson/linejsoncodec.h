#pragma once

#include "IProtocolCodec.h"

// NDJSON 行协议插件：每条 JSON 以 \n 结尾，按行拆包。
// 与内置 FrameCodecV1（二进制长度前缀）形成对比，验证插件框架能承载不同拆包策略。
class LineJsonCodec : public IProtocolCodec {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IProtocolCodec_iid FILE "metadata.json") // 给这个插件添加元数据信息
    Q_INTERFACES(IProtocolCodec) // 告诉 Qt 元对象系统「这个类实现了这个接口」
public:
    explicit LineJsonCodec(QObject* parent = nullptr);

    QString name() const override;
    QString version() const override;
    QByteArray encode(const QJsonObject& frame) override;
    QList<QJsonObject> feed(const QByteArray& bytes) override;
    void reset() override;

private:
    QByteArray buffer_;
};
