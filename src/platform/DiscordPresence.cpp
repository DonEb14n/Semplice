#include "platform/DiscordPresence.h"

#include "core/util/Logger.h"

#include <QCoreApplication>
#include <QDateTime>

#include <cmath>

namespace semplice::platform {

namespace {

constexpr int kRetryMs = 15000;
constexpr qint64 kJumpMs = 2000;

bool sameStatus(const std::optional<discord::Listening>& a, const std::optional<discord::Listening>& b)
{
    if (a.has_value() != b.has_value())
        return false;
    if (!a)
        return true;
    return a->title == b->title && a->artists == b->artists && a->album == b->album && a->durationMs == b->durationMs
           && std::llabs(a->startedAtMs - b->startedAtMs) <= kJumpMs;
}

}  // namespace

DiscordPresence::DiscordPresence(QObject* parent) : QObject(parent)
{
    for (int i = 0; i < 10; ++i)
        m_pipes << QStringLiteral("discord-ipc-%1").arg(i);
    m_retry.setSingleShot(true);
    m_retry.setInterval(kRetryMs);
    connect(&m_retry, &QTimer::timeout, this, [this] {
        m_pipe = 0;
        connectNext();
    });
    m_throttle.setSingleShot(true);
    connect(&m_throttle, &QTimer::timeout, this, [this] {
        if (m_dirty)
            send();
    });
    connect(&m_socket, &QLocalSocket::connected, this, [this] {
        m_buffer.clear();
        m_socket.write(discord::encode(discord::Opcode::Handshake, discord::handshake(m_applicationId)));
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &DiscordPresence::read);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, [this] {
        const bool wasReady = m_ready;
        m_ready = false;
        if (!wanted())
            return;
        if (!wasReady && m_pipe + 1 < m_pipes.size()) {
            ++m_pipe;
            QTimer::singleShot(0, this, &DiscordPresence::connectNext);
        } else {
            m_retry.start();  // Discord is not running (or went away): look again later
        }
    });
}

DiscordPresence::~DiscordPresence()
{
    m_socket.disconnect(this);
    m_socket.abort();  // Discord clears the status of a program whose pipe closes
}

bool DiscordPresence::wanted() const
{
    return m_enabled && !m_applicationId.isEmpty() && !m_refused;
}

void DiscordPresence::setApplicationId(const QString& id)
{
    if (id == m_applicationId)
        return;
    m_applicationId = id;
    m_refused = false;
    drop();
}

void DiscordPresence::setEnabled(bool enabled)
{
    if (enabled == m_enabled)
        return;
    m_enabled = enabled;
    m_refused = false;
    drop();
}

// closes the conversation and starts over if a status is wanted
void DiscordPresence::drop()
{
    m_retry.stop();
    m_throttle.stop();
    m_ready = false;
    m_sent.reset();
    m_socket.abort();
    m_pipe = 0;
    if (wanted() && m_next)
        connectNext();
}

void DiscordPresence::connectNext()
{
    if (!wanted() || m_pipe >= m_pipes.size() || m_socket.state() != QLocalSocket::UnconnectedState)
        return;
    m_socket.connectToServer(m_pipes.at(m_pipe));
}

void DiscordPresence::update(const Playing& playing)
{
    std::optional<discord::Listening> next;
    if (playing.playing && !playing.title.isEmpty())
        next = discord::Listening{playing.title, playing.artists, playing.album,
                                  QDateTime::currentMSecsSinceEpoch() - playing.positionMs, playing.durationMs};
    if (sameStatus(next, m_next))
        return;
    m_next = next;
    if (!wanted())
        return;
    if (m_ready)
        schedule();
    else if (m_next && !m_retry.isActive()) {
        m_pipe = 0;
        connectNext();  // nobody is connected to until something plays
    }
}

void DiscordPresence::read()
{
    m_buffer += m_socket.readAll();
    const QList<discord::Message> messages = discord::decode(m_buffer);
    for (const discord::Message& message : messages) {
        if (message.opcode == discord::Opcode::Ping) {
            m_socket.write(discord::encode(discord::Opcode::Pong, message.payload));
        } else if (message.opcode == discord::Opcode::Close) {
            SLOG_WARN(QStringLiteral("Discord refused the status: %1").arg(message.payload.value(QStringLiteral("message")).toString()));
            m_refused = true;
            m_ready = false;
            m_socket.abort();
            return;
        } else if (message.payload.value(QStringLiteral("evt")).toString() == QLatin1String("READY")) {
            m_ready = true;
            m_sent.reset();
            if (m_next)
                send();
        }
    }
}

void DiscordPresence::schedule()
{
    m_dirty = true;
    if (!m_throttle.isActive())
        send();
}

void DiscordPresence::send()
{
    m_dirty = false;
    if (!m_ready || sameStatus(m_next, m_sent))
        return;
    m_sent = m_next;
    m_socket.write(discord::encode(discord::Opcode::Frame,
                                   discord::setActivity(QCoreApplication::applicationPid(), m_sent ? &*m_sent : nullptr, ++m_nonce)));
    m_throttle.start(m_minimumInterval);
}

}  // namespace semplice::platform
