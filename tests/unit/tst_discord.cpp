#include "core/presence/DiscordProtocol.h"
#include "platform/DiscordPresence.h"

#include <QCoreApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QUuid>
#include <QtTest>

using namespace semplice;
using semplice::platform::DiscordPresence;

namespace {

// Stands where the Discord app would: accepts the pipe, answers the handshake and keeps what it is told.
class FakeDiscord : public QObject {
public:
    explicit FakeDiscord(const QString& name)
    {
        QLocalServer::removeServer(name);
        listening = server.listen(name);
        connect(&server, &QLocalServer::newConnection, this, [this] {
            socket = server.nextPendingConnection();
            connect(socket, &QLocalSocket::readyRead, this, [this] {
                buffer += socket->readAll();
                for (const discord::Message& m : discord::decode(buffer)) {
                    received.append(m);
                    if (m.opcode == discord::Opcode::Handshake)
                        socket->write(discord::encode(discord::Opcode::Frame, {{QStringLiteral("evt"), QStringLiteral("READY")}}));
                }
            });
        });
    }
    QJsonObject activity(int n) const { return received.at(n).payload.value(QStringLiteral("args")).toObject().value(QStringLiteral("activity")).toObject(); }

    QLocalServer server;
    QLocalSocket* socket = nullptr;
    QByteArray buffer;
    QList<discord::Message> received;
    bool listening = false;
};

DiscordPresence::Playing song(const QString& title, qint64 position = 0, bool playing = true)
{
    return {title, QStringLiteral("Artist"), QStringLiteral("Album"), position, 180000, playing};
}

}  // namespace

// M13: the Discord status.
class TstDiscord : public QObject {
    Q_OBJECT

private slots:
    void framesSurviveArrivingInPieces()
    {
        const QByteArray two = discord::encode(discord::Opcode::Ping, {{QStringLiteral("a"), 1}})
                               + discord::encode(discord::Opcode::Frame, {{QStringLiteral("b"), 2}});
        QByteArray buffer = two.left(5);
        QVERIFY(discord::decode(buffer).isEmpty());
        buffer += two.mid(5);
        const auto messages = discord::decode(buffer);
        QCOMPARE(messages.size(), 2);
        QCOMPARE(messages.at(0).opcode, discord::Opcode::Ping);
        QCOMPARE(messages.at(1).payload.value(QStringLiteral("b")).toInt(), 2);
        QVERIFY(buffer.isEmpty());
        buffer = QByteArray(8, '\x7f');  // an absurd length
        QVERIFY(discord::decode(buffer).isEmpty());
        QVERIFY(buffer.isEmpty());
    }

    void theStatusFollowsThePlayerAndIsClearedWhenPaused()
    {
        const QString name = QStringLiteral("semplice-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
        FakeDiscord fake(name);
        QVERIFY(fake.listening);
        DiscordPresence presence;
        presence.setPipeNames({name + QStringLiteral("-nobody"), name});  // the first pipe is not there
        presence.setMinimumInterval(10);
        presence.setApplicationId(QStringLiteral("123456"));
        presence.update(song(QStringLiteral("Before the switch")));
        QTest::qWait(50);
        QVERIFY(fake.received.isEmpty());                       // off by default: nobody is told

        presence.setEnabled(true);
        QTRY_COMPARE(fake.received.size(), 2);
        QCOMPARE(fake.received.at(0).payload.value(QStringLiteral("client_id")).toString(), QStringLiteral("123456"));
        QCOMPARE(fake.activity(1).value(QStringLiteral("details")).toString(), QStringLiteral("Before the switch"));
        QCOMPARE(fake.activity(1).value(QStringLiteral("state")).toString(), QStringLiteral("Artist"));
        QCOMPARE(fake.activity(1).value(QStringLiteral("type")).toInt(), 2);

        presence.update(song(QStringLiteral("Before the switch"), 500));  // time passing is not news
        QTest::qWait(60);
        QCOMPARE(fake.received.size(), 2);
        presence.update(song(QStringLiteral("X")));             // a new track; one-letter names are padded
        QTRY_COMPARE(fake.received.size(), 3);
        QCOMPARE(fake.activity(2).value(QStringLiteral("details")).toString().size(), 2);
        presence.update(song(QStringLiteral("X"), 60000));      // a jump
        QTRY_COMPARE(fake.received.size(), 4);
        presence.update(song(QStringLiteral("X"), 60000, false));  // paused: cleared
        QTRY_COMPARE(fake.received.size(), 5);
        QVERIFY(fake.activity(4).isEmpty());

        presence.setEnabled(false);
        QTRY_COMPARE(fake.socket->state(), QLocalSocket::UnconnectedState);
    }
};

QTEST_GUILESS_MAIN(TstDiscord)
#include "tst_discord.moc"
