#pragma once

#include <QList>
#include <QString>

namespace semplice {

// The words of a track, from its tags (v1.1). `synced`: every line knows when it is sung.
struct LyricLine {
    qint64 ms = 0;
    QString text;  // may be empty in synced lyrics (a pause)
    bool operator==(const LyricLine&) const = default;
};

struct Lyrics {
    QList<LyricLine> lines;
    bool synced = false;

    bool isEmpty() const { return lines.isEmpty(); }
    // the line being sung at `positionMs`: -1 before the first one (or when not synced)
    int lineAt(qint64 positionMs) const;
};

// Text as it lies in a lyrics tag. LRC lines ("[01:02.50] words", several time stamps per line, "[offset:ms]", word
// stamps "<00:01.00>" are dropped) give synced lyrics; anything else is plain text, one line per line.
Lyrics parseLyrics(const QString& text);

// Timed lines as LRC text ("[01:02.50]words", one line each), as it is written into a file's lyrics tag.
QString toLrc(const QList<LyricLine>& lines);

// Reads the lyrics of an audio file (read-only): an ID3v2 synchronised lyrics frame (SYLT) first, else the lyrics text of
// the tag (ID3v2 USLT, Vorbis / MP4 / ASF "lyrics"). Empty when the file has none or cannot be read.
Lyrics readLyrics(const QString& absolutePath);

}  // namespace semplice
