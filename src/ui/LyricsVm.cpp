#include "ui/LyricsVm.h"

#include <QCoreApplication>
#include <QPointer>
#include <QThreadPool>

#include <algorithm>

namespace semplice {

QStringList LyricsVm::lines() const
{
    if (m_syncing)
        return m_draft;
    QStringList out;
    out.reserve(m_lyrics.lines.size());
    for (const LyricLine& l : m_lyrics.lines)
        out << l.text;
    return out;
}

void LyricsVm::setShown(bool shown)
{
    if (shown == m_shown)
        return;
    m_shown = shown;
    emit shownChanged();
}

void LyricsVm::setActive(bool active)
{
    m_active = active;
    if (active)
        load();
    else
        cancelSync();
}

qint64 LyricsVm::timeOf(int line) const
{
    return !m_syncing && m_lyrics.synced && line >= 0 && line < m_lyrics.lines.size() ? m_lyrics.lines.at(line).ms : -1;
}

void LyricsVm::setTrack(const QString& absolutePath, qint64 trackId)
{
    if (absolutePath == m_path)
        return;
    if (m_syncing && !m_saving)
        endSync();   // another track: the marks belong to the one that was left
    m_path = absolutePath;
    m_trackId = trackId;
    m_position = 0;
    if (m_active)
        load();
}

void LyricsVm::reload()
{
    m_loadedPath.clear();
    if (m_active)
        load();
}

void LyricsVm::setPosition(qint64 ms)
{
    m_position = ms;
    follow();
}

void LyricsVm::load()
{
    if (m_path == m_loadedPath)
        return;
    m_loadedPath = m_path;
    const int generation = ++m_generation;
    setLyrics({});   // the words of the previous track do not stay while the new ones are read
    if (m_path.isEmpty())
        return;
    const QString path = m_path;
    const QPointer<LyricsVm> self(this);
    QThreadPool::globalInstance()->start([path, self, generation] {
        const Lyrics lyrics = readLyrics(path);
        QMetaObject::invokeMethod(qApp, [self, generation, lyrics] {
            if (self && self->m_generation == generation)
                self->setLyrics(lyrics);
        }, Qt::QueuedConnection);
    });
}

void LyricsVm::setLyrics(const Lyrics& lyrics)
{
    m_lyrics = lyrics;
    m_current = m_lyrics.lineAt(m_position);
    emit changed();
    emit currentLineChanged();
}

void LyricsVm::follow()
{
    if (m_syncing)
        return;
    const int line = m_lyrics.lineAt(m_position);
    if (line == m_current)
        return;
    m_current = line;
    emit currentLineChanged();
}

// ------------------------------------------------------------------------------------------ tap-to-sync

void LyricsVm::startSync()
{
    if (!canSync())
        return;
    m_draft.clear();
    for (const LyricLine& l : std::as_const(m_lyrics.lines))
        if (!l.text.isEmpty())
            m_draft << l.text;
    if (m_draft.isEmpty())
        return;
    m_marks.clear();
    m_syncing = true;
    emit changed();
    emit currentLineChanged();
    emit syncStarted();
}

void LyricsVm::mark()
{
    if (!m_syncing || m_saving || m_marks.size() >= m_draft.size())
        return;
    // a line cannot begin before the one above it (after the track started over, its marks wait for the music to get there)
    if (!m_marks.isEmpty() && m_position < m_marks.last())
        return;
    m_marks << m_position;
    emit currentLineChanged();
}

void LyricsVm::undoMark()
{
    if (!m_syncing || m_saving || m_marks.isEmpty())
        return;
    const qint64 taken = m_marks.takeLast();
    emit currentLineChanged();
    emit seekRequested(std::max<qint64>(0, taken - 3000));   // hear that place again
}

void LyricsVm::restartSync()
{
    if (!m_syncing || m_saving)
        return;
    m_marks.clear();
    emit currentLineChanged();
    emit syncStarted();
}

void LyricsVm::cancelSync()
{
    if (m_syncing && !m_saving)
        endSync();
}

void LyricsVm::endSync()
{
    m_syncing = false;
    m_saving = false;
    m_saveFailed = false;
    m_marks.clear();
    m_draft.clear();
    m_current = m_lyrics.lineAt(m_position);
    emit changed();
    emit currentLineChanged();
    emit syncEnded();
}

void LyricsVm::saveSync()
{
    if (!canSave())
        return;
    QList<LyricLine> lines;
    for (int i = 0; i < m_draft.size(); ++i)
        lines.append({m_marks.at(i), m_draft.at(i)});
    m_saving = true;
    m_saveFailed = false;
    emit changed();
    emit currentLineChanged();
    emit saveRequested(m_trackId, toLrc(lines));
}

void LyricsVm::saved(qint64 trackId, const QString& lrc, bool ok)
{
    if (!m_saving || trackId != m_trackId)
        return;
    if (!ok) {   // the marks stay: saving can be tried again
        m_saving = false;
        m_saveFailed = true;
        emit changed();
        emit currentLineChanged();
        return;
    }
    m_lyrics = parseLyrics(lrc);
    endSync();
}

}  // namespace semplice
