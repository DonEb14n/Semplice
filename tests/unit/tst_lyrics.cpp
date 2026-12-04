#include "TestAudioFiles.h"

#include "core/tags/IAtomicReplace.h"
#include "core/tags/Lyrics.h"
#include "core/tags/TagService.h"

#include <QTemporaryDir>
#include <QtTest>

#include <mpegfile.h>
#include <id3v2tag.h>
#include <synchronizedlyricsframe.h>
#include <unsynchronizedlyricsframe.h>
#include <tpropertymap.h>
#include <flacfile.h>

using namespace semplice;
using namespace semplice::testing;

namespace {
TagLib::FileName nameOf(const std::wstring& wide) { return TagLib::FileName(wide.c_str()); }
}

// v1.1: lyrics from the tags of a file.
class TstLyrics : public QObject {
    Q_OBJECT

private slots:
    void addDemoLyricsWhenAsked()   // for looking at the full-screen player by hand: SEMPLICE_ADD_LYRICS=<mp3 of a test library>
    {
        const QString path = qEnvironmentVariable("SEMPLICE_ADD_LYRICS");
        if (path.isEmpty())
            return;
        const std::wstring w = path.toStdWString();
        TagLib::MPEG::File f(nameOf(w));
        auto* frame = new TagLib::ID3v2::UnsynchronizedLyricsFrame(TagLib::String::UTF8);
        QString text;
        for (int i = 0; i < 40; ++i)
            text += (qEnvironmentVariableIsSet("SEMPLICE_PLAIN_LYRICS") ? QString() : QStringLiteral("[00:%1.00]").arg(i + 1, 2, 10, QLatin1Char('0')))
                    + QStringLiteral("This is line number %1 of the demo lyrics\n").arg(i + 1);
        frame->setText(TagLib::String(text.toUtf8().constData(), TagLib::String::UTF8));
        f.ID3v2Tag(true)->addFrame(frame);
        QVERIFY(f.save());
    }

    void lrcTextBecomesSyncedLinesInOrder()
    {
        const Lyrics l = parseLyrics(QStringLiteral("[ar:Someone]\n[offset:500]\n[00:12.5]second\r\n[00:02.00][00:40]first and again\n[00:20.250] <00:20.30>words <00:21.00>here\n[00:30]\n"));
        QVERIFY(l.synced);
        QCOMPARE(l.lines.size(), 5);
        QCOMPARE(l.lines.at(0), (LyricLine{1500, QStringLiteral("first and again")}));
        QCOMPARE(l.lines.at(1), (LyricLine{12000, QStringLiteral("second")}));
        QCOMPARE(l.lines.at(2), (LyricLine{19750, QStringLiteral("words here")}));
        QCOMPARE(l.lines.at(3).text, QString());
        QCOMPARE(l.lines.at(4), (LyricLine{39500, QStringLiteral("first and again")}));
        QCOMPARE(l.lineAt(0), -1);
        QCOMPARE(l.lineAt(1500), 0);
        QCOMPARE(l.lineAt(19000), 1);
        QCOMPARE(l.lineAt(999999), 4);
    }

    void timedLinesBecomeLrcTextAndReplaceTheOldLyrics()
    {
        const QList<LyricLine> lines{{1234, QStringLiteral("one")}, {65999, QStringLiteral("two")}};
        const QString lrc = toLrc(lines);
        QCOMPARE(lrc, QStringLiteral("[00:01.23]one\x0A[01:06.00]two\x0A"));
        QCOMPARE(parseLyrics(lrc).lines.size(), 2);

        // a file with an old synchronised frame and old text: writing new lyrics replaces both
        QTemporaryDir dir;
        const QString path = writeTinyAudio(dir.path(), QStringLiteral("d"), AudioFormat::Mp3, 4);
        {
            const std::wstring w = path.toStdWString();
            TagLib::MPEG::File f(nameOf(w));
            auto* old = new TagLib::ID3v2::SynchronizedLyricsFrame(TagLib::String::UTF8);
            old->setTimestampFormat(TagLib::ID3v2::SynchronizedLyricsFrame::AbsoluteMilliseconds);
            old->setType(TagLib::ID3v2::SynchronizedLyricsFrame::Lyrics);
            old->setSynchedText({{5u, TagLib::String("stale", TagLib::String::UTF8)}});
            f.ID3v2Tag(true)->addFrame(old);
            auto* text = new TagLib::ID3v2::UnsynchronizedLyricsFrame(TagLib::String::UTF8);
            text->setDescription("SOMEWHERE.NET");
            text->setText("old words");
            f.ID3v2Tag(true)->addFrame(text);
            QVERIFY(f.save());
        }
        PortableAtomicReplace replace;
        TagService tagger(replace);
        TagWrite write;
        write.title = QStringLiteral("T");
        write.artists = {QStringLiteral("A")};
        write.lyrics = lrc;
        const auto r = tagger.write(path, write);
        QVERIFY2(r.ok(), r.ok() ? "" : qPrintable(r.error().devMessage));
        const Lyrics read = readLyrics(path);
        QVERIFY(read.synced);
        QCOMPARE(read.lines.size(), 2);
        QCOMPARE(read.lines.first().text, QStringLiteral("one"));
    }

    void plainTextStaysPlain()
    {
        const Lyrics l = parseLyrics(QStringLiteral("\n\nFirst line\n\nSecond line\n\n"));
        QVERIFY(!l.synced);
        QCOMPARE(l.lines.size(), 3);
        QCOMPARE(l.lines.first().text, QStringLiteral("First line"));
        QCOMPARE(l.lineAt(5000), -1);
        QVERIFY(parseLyrics(QString()).isEmpty());
    }

    void lyricsAreReadFromFilesAndSurviveTagWriting()
    {
        QTemporaryDir dir;
        const QString mp3 = writeTinyAudio(dir.path(), QStringLiteral("a"), AudioFormat::Mp3, 1);
        const QString synced = writeTinyAudio(dir.path(), QStringLiteral("b"), AudioFormat::Mp3, 2);
        const QString flac = writeTinyAudio(dir.path(), QStringLiteral("c"), AudioFormat::Flac, 3);
        QVERIFY(readLyrics(mp3).isEmpty());
        {
            const std::wstring w = mp3.toStdWString();
            TagLib::MPEG::File f(nameOf(w));
            auto* frame = new TagLib::ID3v2::UnsynchronizedLyricsFrame(TagLib::String::UTF8);
            frame->setText(TagLib::String("[00:01.00]one\n[00:02.00]two", TagLib::String::UTF8));
            f.ID3v2Tag(true)->addFrame(frame);
            QVERIFY(f.save());
        }
        {
            const std::wstring w = synced.toStdWString();
            TagLib::MPEG::File f(nameOf(w));
            auto* frame = new TagLib::ID3v2::SynchronizedLyricsFrame(TagLib::String::UTF8);
            frame->setTimestampFormat(TagLib::ID3v2::SynchronizedLyricsFrame::AbsoluteMilliseconds);
            frame->setType(TagLib::ID3v2::SynchronizedLyricsFrame::Lyrics);
            frame->setSynchedText({{100u, TagLib::String("alpha", TagLib::String::UTF8)}, {900u, TagLib::String("beta", TagLib::String::UTF8)}});
            f.ID3v2Tag(true)->addFrame(frame);
            QVERIFY(f.save());
        }
        {
            const std::wstring w = flac.toStdWString();
            TagLib::FLAC::File f(nameOf(w));
            TagLib::PropertyMap map = f.properties();
            map.replace("LYRICS", TagLib::String("plain words", TagLib::String::UTF8));
            f.setProperties(map);
            QVERIFY(f.save());
        }
        QCOMPARE(readLyrics(mp3).lines.size(), 2);
        QVERIFY(readLyrics(mp3).synced);
        QCOMPARE(readLyrics(synced).lines.at(1), (LyricLine{900, QStringLiteral("beta")}));
        QCOMPARE(readLyrics(flac).lines.first().text, QStringLiteral("plain words"));

        // the tags the library writes into its copies leave the lyrics alone
        PortableAtomicReplace replace;
        TagService tagger(replace);
        TagWrite write;
        write.title = QStringLiteral("New title");
        write.artists = {QStringLiteral("A")};
        for (const QString& path : {mp3, synced, flac}) {
            const auto r = tagger.write(path, write);
            QVERIFY2(r.ok(), r.ok() ? "" : qPrintable(r.error().devMessage));
        }
        QCOMPARE(readLyrics(mp3).lines.size(), 2);
        QCOMPARE(readLyrics(synced).lines.size(), 2);
        QCOMPARE(readLyrics(flac).lines.first().text, QStringLiteral("plain words"));
    }
};

QTEST_GUILESS_MAIN(TstLyrics)
#include "tst_lyrics.moc"
