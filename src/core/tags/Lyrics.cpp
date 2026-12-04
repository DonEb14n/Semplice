#include "core/tags/Lyrics.h"

#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

namespace semplice {

int Lyrics::lineAt(qint64 positionMs) const
{
    if (!synced)
        return -1;
    const auto after = std::upper_bound(lines.cbegin(), lines.cend(), positionMs, [](qint64 ms, const LyricLine& l) { return ms < l.ms; });
    return static_cast<int>(after - lines.cbegin()) - 1;
}

QString toLrc(const QList<LyricLine>& lines)
{
    QString out;
    for (const LyricLine& l : lines) {
        const qint64 hundredths = std::max<qint64>(0, l.ms + 5) / 10;
        out += QStringLiteral("[%1:%2.%3]%4\n")
                   .arg(hundredths / 6000, 2, 10, QLatin1Char('0'))
                   .arg(hundredths / 100 % 60, 2, 10, QLatin1Char('0'))
                   .arg(hundredths % 100, 2, 10, QLatin1Char('0'))
                   .arg(l.text);
    }
    return out;
}

Lyrics parseLyrics(const QString& text)
{
    static const QRegularExpression stamp(QStringLiteral("^\\s*\\[(\\d{1,3}):(\\d{1,2})(?:[.:](\\d{1,3}))?\\]"));
    static const QRegularExpression meta(QStringLiteral("^\\s*\\[(ar|ti|al|au|by|re|ve|length|offset|la)\\s*:(.*)\\]\\s*$"),
                                         QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression wordStamp(QStringLiteral("<\\d{1,3}:\\d{1,2}(?:[.:]\\d{1,3})?>"));

    QString normalized = text;
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace(QLatin1Char('\r'), QLatin1Char('\n'));
    const QStringList raw = normalized.split(QLatin1Char('\n'));

    Lyrics synced;
    Lyrics plain;
    qint64 offset = 0;
    for (const QString& line : raw) {
        if (const auto m = meta.match(line); m.hasMatch()) {
            if (m.captured(1).compare(QStringLiteral("offset"), Qt::CaseInsensitive) == 0)
                offset = m.captured(2).trimmed().toLongLong();  // positive: the words come earlier
            continue;
        }
        QString rest = line;
        QList<qint64> times;
        for (auto m = stamp.match(rest); m.hasMatch(); m = stamp.match(rest)) {
            const QString fraction = m.captured(3);
            const qint64 ms = fraction.isEmpty() ? 0 : fraction.leftJustified(3, QLatin1Char('0')).toLongLong();
            times << m.captured(1).toLongLong() * 60000 + m.captured(2).toLongLong() * 1000 + ms;
            rest = rest.mid(m.capturedEnd(0));
        }
        const QString words = rest.remove(wordStamp).trimmed();
        for (qint64 t : std::as_const(times))
            synced.lines.append({t, words});
        if (times.isEmpty())
            plain.lines.append({0, words});
    }
    if (!synced.lines.isEmpty()) {
        for (LyricLine& l : synced.lines)
            l.ms = std::max<qint64>(0, l.ms - offset);
        std::stable_sort(synced.lines.begin(), synced.lines.end(), [](const LyricLine& a, const LyricLine& b) { return a.ms < b.ms; });
        synced.synced = true;
        return synced;
    }
    // plain text: empty lines at both ends say nothing
    while (!plain.lines.isEmpty() && plain.lines.first().text.isEmpty())
        plain.lines.removeFirst();
    while (!plain.lines.isEmpty() && plain.lines.last().text.isEmpty())
        plain.lines.removeLast();
    return plain;
}

}  // namespace semplice
