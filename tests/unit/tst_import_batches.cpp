#include "core/services/ImportBatches.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace semplice;

// 1.2: a dropped folder with subfolders is not one album: every folder with music is added on its own, one after the other.
class TstImportBatches : public QObject {
    Q_OBJECT

    static void touch(const QString& path)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("x");
    }

    static QStringList names(const QStringList& files)
    {
        QStringList out;
        for (const QString& f : files)
            out << QFileInfo(f).fileName();
        return out;
    }

private slots:
    void everyFolderWithMusicIsABatchInOrder()
    {
        QTemporaryDir dir;
        const QString root = dir.path() + QStringLiteral("/Music");
        touch(root + QStringLiteral("/Band/Album 2/01 b.mp3"));
        touch(root + QStringLiteral("/Band/Album 2/02 b.mp3"));
        touch(root + QStringLiteral("/Band/Album 10/01 c.flac"));
        touch(root + QStringLiteral("/Band/Album 1/01 a.mp3"));
        touch(root + QStringLiteral("/Band/Album 1/cover.jpg"));        // not music
        touch(root + QStringLiteral("/Band/Album 1/notes.txt"));
        QDir().mkpath(root + QStringLiteral("/Empty"));
        const QList<QStringList> batches = splitImportBatches({root});
        QCOMPARE(batches.size(), 3);
        QCOMPARE(names(batches.at(0)), (QStringList{QStringLiteral("01 a.mp3")}));                                  // Album 1
        QCOMPARE(names(batches.at(1)), (QStringList{QStringLiteral("01 b.mp3"), QStringLiteral("02 b.mp3")}));      // Album 2
        QCOMPARE(names(batches.at(2)), (QStringList{QStringLiteral("01 c.flac")}));                                 // Album 10 (numbers count as numbers)
    }

    void discFoldersBelongToTheirAlbum()
    {
        QTemporaryDir dir;
        const QString album = dir.path() + QStringLiteral("/Big Album");
        touch(album + QStringLiteral("/CD 1/01.mp3"));
        touch(album + QStringLiteral("/CD 1/02.mp3"));
        touch(album + QStringLiteral("/Disc 2/01.mp3"));
        touch(dir.path() + QStringLiteral("/Other/01.mp3"));
        const QList<QStringList> batches = splitImportBatches({dir.path()});
        QCOMPARE(batches.size(), 2);
        QCOMPARE(batches.at(1).size(), 1);       // Other
        QCOMPARE(batches.at(0).size(), 3);       // Big Album with both discs
    }

    void looseFilesAndTheFolderAboveSubfoldersComeFirst()
    {
        QTemporaryDir dir;
        touch(dir.path() + QStringLiteral("/Mix/01.mp3"));
        touch(dir.path() + QStringLiteral("/Mix/Bonus/01.mp3"));
        touch(dir.path() + QStringLiteral("/single.mp3"));
        const QList<QStringList> batches = splitImportBatches({dir.path() + QStringLiteral("/Mix"), dir.path() + QStringLiteral("/single.mp3")});
        QCOMPARE(batches.size(), 3);
        QCOMPARE(names(batches.at(0)), QStringList{QStringLiteral("single.mp3")});    // what was dropped as files
        QCOMPARE(batches.at(1).size(), 1);                                            // Mix itself
        QCOMPARE(batches.at(2).size(), 1);                                            // Mix/Bonus
        QVERIFY(batches.at(1).first().endsWith(QStringLiteral("/Mix/01.mp3")));
    }

    void oneFolderOrNoMusicGivesAtMostOneBatch()
    {
        QTemporaryDir dir;
        touch(dir.path() + QStringLiteral("/A/01.mp3"));
        touch(dir.path() + QStringLiteral("/A/02.mp3"));
        QCOMPARE(splitImportBatches({dir.path() + QStringLiteral("/A")}).size(), 1);
        QCOMPARE(splitImportBatches({dir.path() + QStringLiteral("/A/01.mp3"), dir.path() + QStringLiteral("/A/01.mp3")}).first().size(), 1);   // the same file twice
        QVERIFY(splitImportBatches({dir.path() + QStringLiteral("/nowhere")}).isEmpty());
        touch(dir.path() + QStringLiteral("/B/readme.txt"));
        QVERIFY(splitImportBatches({dir.path() + QStringLiteral("/B")}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TstImportBatches)
#include "tst_import_batches.moc"
