#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace semplice::discord {

// The frames of Discord's local pipe (docs/design-notes/M13-discord.md): int32 opcode | int32 length | JSON.
enum class Opcode : qint32 { Handshake = 0, Frame = 1, Close = 2, Ping = 3, Pong = 4 };

struct Message {
    Opcode opcode = Opcode::Frame;
    QJsonObject payload;
};

// What is playing, as it is shown on Discord.
struct Listening {
    QString title;
    QString artists;
    QString album;
    qint64 startedAtMs = 0;  // wall clock: now minus the position
    qint64 durationMs = 0;
};

QByteArray encode(Opcode opcode, const QJsonObject& payload);
// Takes every complete frame off the front of `buffer`. A frame that cannot be one (absurd length) empties the buffer.
QList<Message> decode(QByteArray& buffer);

QJsonObject handshake(const QString& applicationId);
// SET_ACTIVITY for the process `pid`; without `listening` the status is cleared.
QJsonObject setActivity(qint64 pid, const Listening* listening, int nonce);

}  // namespace semplice::discord
