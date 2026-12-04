#include "core/presence/DiscordProtocol.h"

#include <QJsonDocument>
#include <QtEndian>

namespace semplice::discord {

namespace {

constexpr qint32 kMaxFrame = 64 * 1024;

// Discord wants 2 to 128 characters in its text fields
QString field(const QString& text)
{
    QString out = text.trimmed().left(128);
    while (out.size() < 2)
        out += QChar(0x2002);  // a wide space
    return out;
}

}  // namespace

QByteArray encode(Opcode opcode, const QJsonObject& payload)
{
    const QByteArray json = QJsonDocument(payload).toJson(QJsonDocument::Compact);
    QByteArray out(8, '\0');
    qToLittleEndian(static_cast<qint32>(opcode), out.data());
    qToLittleEndian(static_cast<qint32>(json.size()), out.data() + 4);
    return out + json;
}

QList<Message> decode(QByteArray& buffer)
{
    QList<Message> out;
    while (buffer.size() >= 8) {
        const qint32 opcode = qFromLittleEndian<qint32>(buffer.constData());
        const qint32 length = qFromLittleEndian<qint32>(buffer.constData() + 4);
        if (length < 0 || length > kMaxFrame) {
            buffer.clear();
            break;
        }
        if (buffer.size() < 8 + length)
            break;
        out.append({static_cast<Opcode>(opcode), QJsonDocument::fromJson(buffer.mid(8, length)).object()});
        buffer.remove(0, 8 + length);
    }
    return out;
}

QJsonObject handshake(const QString& applicationId)
{
    return {{QStringLiteral("v"), 1}, {QStringLiteral("client_id"), applicationId}};
}

QJsonObject setActivity(qint64 pid, const Listening* listening, int nonce)
{
    QJsonObject args{{QStringLiteral("pid"), static_cast<double>(pid)}};
    if (listening) {
        QJsonObject activity{{QStringLiteral("type"), 2},  // "Listening to"
                             {QStringLiteral("details"), field(listening->title)}};
        if (!listening->artists.isEmpty())
            activity.insert(QStringLiteral("state"), field(listening->artists));
        if (listening->durationMs > 0)
            activity.insert(QStringLiteral("timestamps"),
                            QJsonObject{{QStringLiteral("start"), static_cast<double>(listening->startedAtMs)},
                                        {QStringLiteral("end"), static_cast<double>(listening->startedAtMs + listening->durationMs)}});
        QJsonObject assets{{QStringLiteral("large_image"), QStringLiteral("semplice")}};
        if (!listening->album.isEmpty())
            assets.insert(QStringLiteral("large_text"), field(listening->album));
        activity.insert(QStringLiteral("assets"), assets);
        args.insert(QStringLiteral("activity"), activity);
    }
    return {{QStringLiteral("cmd"), QStringLiteral("SET_ACTIVITY")}, {QStringLiteral("args"), args}, {QStringLiteral("nonce"), QString::number(nonce)}};
}

}  // namespace semplice::discord
