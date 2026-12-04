#pragma once

#include "core/presence/DiscordProtocol.h"

#include <QLocalSocket>
#include <QObject>
#include <QStringList>
#include <QTimer>

#include <optional>

namespace semplice::platform {

// The Discord status (docs/design-notes/M13-discord.md): talks to the Discord app of this computer through its local pipe.
// Switched off until setEnabled(true); does nothing without an application id. Everything is asynchronous.
class DiscordPresence : public QObject {
    Q_OBJECT
public:
    struct Playing {
        QString title;
        QString artists;
        QString album;
        qint64 positionMs = 0;
        qint64 durationMs = 0;
        bool playing = false;
    };

    explicit DiscordPresence(QObject* parent = nullptr);
    ~DiscordPresence() override;

    void setApplicationId(const QString& id);
    void setEnabled(bool enabled);
    void update(const Playing& playing);

    // tests: the pipes that are tried and the shortest time between two status messages
    void setPipeNames(const QStringList& names) { m_pipes = names; }
    void setMinimumInterval(int ms) { m_minimumInterval = ms; }
    bool isReady() const { return m_ready; }

private:
    bool wanted() const;
    void connectNext();
    void drop();
    void read();
    void schedule();
    void send();

    QLocalSocket m_socket;
    QTimer m_retry;
    QTimer m_throttle;
    QByteArray m_buffer;
    QStringList m_pipes;
    QString m_applicationId;
    std::optional<discord::Listening> m_next;  // what Discord should show (nothing: cleared)
    std::optional<discord::Listening> m_sent;
    int m_pipe = 0;
    int m_nonce = 0;
    int m_minimumInterval = 4000;
    bool m_enabled = false;
    bool m_ready = false;
    bool m_dirty = false;
    bool m_refused = false;  // Discord closed the conversation (a wrong application id): not tried again until it changes
};

}  // namespace semplice::platform
