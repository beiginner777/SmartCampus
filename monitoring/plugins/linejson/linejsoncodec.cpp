#include "linejsoncodec.h"

#include <QJsonDocument>

LineJsonCodec::LineJsonCodec(QObject* parent) : IProtocolCodec(parent) {}

QString LineJsonCodec::name() const { return QStringLiteral("LineJsonCodec"); }
QString LineJsonCodec::version() const { return QStringLiteral("1.0"); }

QByteArray LineJsonCodec::encode(const QJsonObject& frame) {
    QByteArray out = QJsonDocument(frame).toJson(QJsonDocument::Compact);
    out.append('\n');
    return out;
}

QList<QJsonObject> LineJsonCodec::feed(const QByteArray& bytes) {
    buffer_.append(bytes);
    QList<QJsonObject> frames;

    int pos = 0;
    while (pos < buffer_.size()) {
        const int nl = buffer_.indexOf('\n', pos);
        if (nl < 0) {
            break;  // 无完整行，等更多数据
        }
        const QByteArray line = buffer_.mid(pos, nl - pos);
        pos = nl + 1;

        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            QJsonObject frame = doc.object();
            frames.append(frame);
            emit frameDecoded(frame);
        } else {
            emit error(QStringLiteral("NDJSON 解析失败: %1").arg(err.errorString()));
        }
    }

    if (pos > 0) {
        buffer_.remove(0, pos);
    }
    return frames;
}

void LineJsonCodec::reset() {
    buffer_.clear();
}
