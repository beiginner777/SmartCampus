#include "FrameCodecV1.h"

namespace {

constexpr int kHeaderSize = 10;                      // length(4) + msg_type(2) + seq(4)
constexpr quint32 kMaxPacketSize = 1024 * 1024;      // 单包上限 1MB

// 网络字节序 = 大端，手动写入/读取，不依赖本机字节序
inline void put_u16(QByteArray& out, quint16 v) {
    out.append(char((v >> 8) & 0xff));
    out.append(char(v & 0xff));
}
inline void put_u32(QByteArray& out, quint32 v) {
    out.append(char((v >> 24) & 0xff));
    out.append(char((v >> 16) & 0xff));
    out.append(char((v >> 8) & 0xff));
    out.append(char(v & 0xff));
}
inline quint16 get_u16(const char* p) {
    return quint16((quint16(quint8(p[0])) << 8) | quint8(p[1]));
}
inline quint32 get_u32(const char* p) {
    return (quint32(quint8(p[0])) << 24) | (quint32(quint8(p[1])) << 16)
         | (quint32(quint8(p[2])) << 8) | quint32(quint8(p[3]));
}

}  // namespace

FrameCodecV1::FrameCodecV1(QObject* parent) : IProtocolCodec(parent) {}

QString FrameCodecV1::name() const { return QStringLiteral("FrameCodecV1"); }
QString FrameCodecV1::version() const { return QStringLiteral("1.0"); }

QByteArray FrameCodecV1::encode(const QJsonObject& frame) {
    const quint16 msgType = quint16(frame.value(QStringLiteral("msg_type")).toInt());
    const quint32 seq = quint32(frame.value(QStringLiteral("seq")).toInt());
    const QByteArray body = frame.value(QStringLiteral("body")).toString().toUtf8();

    QByteArray out;
    out.reserve(kHeaderSize + body.size());
    put_u32(out, quint32(body.size())); // length = body 长度（不含头）
    put_u16(out, msgType);
    put_u32(out, seq);
    out.append(body);
    return out;
}

QList<QJsonObject> FrameCodecV1::feed(const QByteArray& bytes) {
    buffer_.append(bytes);
    QList<QJsonObject> frames;

    while (!error_ && buffer_.size() >= kHeaderSize) {
        const char* h = buffer_.constData();
        const quint32 length = get_u32(h);
        if (length > kMaxPacketSize) {
            error_ = true;
            buffer_.clear();
            emit error(QStringLiteral("帧长度越界：length=%1 > %2").arg(length).arg(kMaxPacketSize));
            break;
        }

        const int total = kHeaderSize + int(length);
        if (buffer_.size() < total) {
            break; // 半包，等待更多数据
        }

        const quint16 msgType = get_u16(h + 4);
        const quint32 seq = get_u32(h + 6);
        const QByteArray body = buffer_.mid(kHeaderSize, int(length));
        buffer_.remove(0, total); // 丢弃已消费部分

        QJsonObject frame;
        frame.insert(QStringLiteral("msg_type"), int(msgType));
        frame.insert(QStringLiteral("seq"), qint64(seq));
        frame.insert(QStringLiteral("body"), QString::fromUtf8(body));
        frames.append(frame);
        emit frameDecoded(frame);
    }
    return frames;
}

void FrameCodecV1::reset() {
    buffer_.clear();
    error_ = false;
}
