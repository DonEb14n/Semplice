#pragma once

#include "core/tags/Lyrics.h"

#include <QObject>
#include <QList>
#include <QStringList>

namespace semplice {

// The lyrics of the playing track for the full-screen player. The file is read on a pool thread, and only while somebody
// looks (setActive). Tap-to-sync: while the track plays again from the start, the owner marks the moment each line begins;
// the timed lines are then written into the file (saveRequested, answered by saved).
class LyricsVm : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed FINAL)
    Q_PROPERTY(bool synced READ synced NOTIFY changed FINAL)
    Q_PROPERTY(QStringList lines READ lines NOTIFY changed FINAL)
    Q_PROPERTY(int currentLine READ currentLine NOTIFY currentLineChanged FINAL)   // -1: none (yet), or plain lyrics
    Q_PROPERTY(bool shown READ shown WRITE setShown NOTIFY shownChanged FINAL)     // the owner may put the words away
    Q_PROPERTY(bool canSync READ canSync NOTIFY changed FINAL)
    Q_PROPERTY(bool syncing READ syncing NOTIFY changed FINAL)                     // `lines` are the lines to be timed
    Q_PROPERTY(int marked READ marked NOTIFY currentLineChanged FINAL)             // how many lines have their time
    Q_PROPERTY(bool canSave READ canSave NOTIFY currentLineChanged FINAL)
    Q_PROPERTY(bool saving READ saving NOTIFY changed FINAL)
    Q_PROPERTY(bool saveFailed READ saveFailed NOTIFY changed FINAL)           // the last try to write them did not work
public:
    explicit LyricsVm(QObject* parent = nullptr) : QObject(parent) {}

    bool available() const { return !m_lyrics.isEmpty(); }
    bool synced() const { return !m_syncing && m_lyrics.synced; }
    QStringList lines() const;
    int currentLine() const { return m_syncing ? marked() - 1 : m_current; }
    bool canSync() const { return !m_syncing && m_trackId > 0 && !m_lyrics.isEmpty(); }
    bool syncing() const { return m_syncing; }
    int marked() const { return static_cast<int>(m_marks.size()); }
    bool canSave() const { return m_syncing && !m_saving && !m_draft.isEmpty() && m_marks.size() == m_draft.size(); }
    bool saving() const { return m_saving; }
    bool saveFailed() const { return m_saveFailed; }
    bool shown() const { return m_shown; }
    void setShown(bool shown);

    Q_INVOKABLE void setActive(bool active);
    Q_INVOKABLE qint64 timeOf(int line) const;     // where a synced line begins (to jump there)

    Q_INVOKABLE void startSync();
    Q_INVOKABLE void mark();                       // the next line begins now
    Q_INVOKABLE void undoMark();
    Q_INVOKABLE void restartSync();
    Q_INVOKABLE void cancelSync();
    Q_INVOKABLE void saveSync();
    void saved(qint64 trackId, const QString& lrc, bool ok);

    void setTrack(const QString& absolutePath, qint64 trackId = 0);   // empty = nothing is playing
    void setPosition(qint64 ms);
    void reload();                                 // the file of the track was rewritten
    void setLyrics(const Lyrics& lyrics);

signals:
    void changed();
    void currentLineChanged();
    void shownChanged();
    void syncStarted();                            // play the track from its start (again)
    void syncEnded();
    void seekRequested(qint64 ms);
    void saveRequested(qint64 trackId, const QString& lrc);

private:
    void load();
    void follow();
    void endSync();

    QString m_path;
    QString m_loadedPath;
    Lyrics m_lyrics;
    qint64 m_position = 0;
    int m_current = -1;
    int m_generation = 0;
    bool m_active = false;
    bool m_shown = true;
    qint64 m_trackId = 0;
    QStringList m_draft;       // the lines being timed
    QList<qint64> m_marks;
    bool m_syncing = false;
    bool m_saving = false;
    bool m_saveFailed = false;
};

}  // namespace semplice
