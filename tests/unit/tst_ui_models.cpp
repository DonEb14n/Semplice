#include "PlaybackFakes.h"

#include "core/services/SettingsService.h"
#include "ui/CoverPalette.h"
#include "ui/LyricsVm.h"
#include "ui/BannerVm.h"
#include "ui/LibraryListModel.h"
#include "ui/LibraryVm.h"
#include "ui/NavigationVm.h"
#include "ui/PlayerVm.h"
#include "ui/QueueVm.h"
#include "ui/SettingsVm.h"
#include "ui/SearchVm.h"
#include "ui/CardVms.h"
#include "ui/ShareVm.h"

#include <QSignalSpy>
#include <QtTest>

using namespace semplice;
using namespace semplice::testing;

namespace {
QList<ListRow> rows(int n, const QString& prefix = QStringLiteral("Item"))
{
    QList<ListRow> out;
    for (int i = 1; i <= n; ++i)
        out.append({i, QStringLiteral("%1 %2").arg(prefix).arg(i), QStringLiteral("Sub %1").arg(i), i % 2 ? QStringLiteral("Artists/A B/cover.jpg") : QString(), 100 + i, 2000 + i, 1});
    return out;
}
}  // namespace

// M6: the GUI-side view-models, without QML.
class TstUiModels : public QObject {
    Q_OBJECT

private slots:
    void theTracksOfAPlaylistCanBeSortedAndFiltered()
    {
        auto row = [](int id, const QString& title, AlbumType type) {
            TrackRow r;
            r.id = id;
            r.position = id;
            r.title = title;
            r.albumType = static_cast<int>(type);
            return r;
        };
        TrackTableModel model;
        model.setRows({row(1, QStringLiteral("b"), AlbumType::Album), row(2, QStringLiteral("a"), AlbumType::Single),
                       row(3, QStringLiteral("c"), AlbumType::Album)}, QString());
        QSignalSpy changed(&model, &TrackTableModel::viewChanged);
        QVERIFY(!model.viewActive());
        QCOMPARE(model.shownTrackIds(), (QVariantList{1, 2, 3}));
        model.chooseSort(TrackViewSettings::Alphabetical);
        QVERIFY(model.viewActive());
        QCOMPARE(model.shownTrackIds(), (QVariantList{2, 1, 3}));
        QCOMPARE(model.data(model.index(0, 0), TrackTableModel::PositionRole).toInt(), 1);   // numbered as listed
        model.toggleType(static_cast<int>(AlbumType::Single));                               // singles are hidden
        QCOMPARE(model.shownTrackIds(), (QVariantList{1, 3}));
        QCOMPARE(model.count(), 2);
        QCOMPARE(model.total(), 3);
        QCOMPARE(model.trackAt(0), qint64(1));
        model.resetView();
        QVERIFY(!model.viewActive());
        QCOMPARE(model.shownTrackIds(), (QVariantList{1, 2, 3}));
        QVERIFY(changed.count() >= 3);
    }

    void ownedSongsStayInANewPlaylistAndAlbum()
    {
        ShareTrackNode fresh;
        fresh.title = QStringLiteral("new");
        ShareTrackNode owned;
        owned.title = QStringLiteral("owned");
        owned.existing = true;
        ShareAlbumNode album;
        album.title = QStringLiteral("Record");
        album.tracks = {fresh, owned};
        SharePlaylistNode mix;
        mix.name = QStringLiteral("Mix");
        mix.tracks = {owned};                        // nothing new in it, the list itself is
        ShareTree tree;
        tree.importing = true;
        tree.albums = {album};
        tree.playlists = {mix};
        ShareVm page(nullptr, QStringLiteral("en"));
        QSignalSpy wanted(&page, &ShareVm::importRequested);
        page.openFile(QUrl::fromLocalFile(QStringLiteral("C:/nowhere/a.smpl")));
        page.setTree(tree);
        page.importNow();
        QCOMPARE(wanted.count(), 1);
        const ImportSelection pick = wanted.first().at(1).value<ImportSelection>();
        QVERIFY(pick.keys.contains(QStringLiteral("track:0:0")));
        QVERIFY(pick.keys.contains(QStringLiteral("track:0:1")));
        QVERIFY(pick.keys.contains(QStringLiteral("ptrack:0:0")));
    }

    void aTrackThatOnlyGetsTimingCanBeImported()
    {
        ShareTree tree;
        tree.importing = true;
        ShareAlbumNode album;
        album.title = QStringLiteral("Words");
        album.existing = true;
        ShareTrackNode timed;
        timed.title = QStringLiteral("a");
        timed.existing = true;
        timed.addsTiming = true;
        ShareTrackNode owned;
        owned.title = QStringLiteral("b");
        owned.existing = true;
        album.tracks = {timed, owned};
        tree.albums = {album};
        ShareVm page(nullptr, QStringLiteral("en"));
        QSignalSpy wanted(&page, &ShareVm::importRequested);
        page.openFile(QUrl::fromLocalFile(QStringLiteral("C:/nowhere/a.smpl")));
        page.setTree(tree);
        QVERIFY(page.canGo());                       // everything is owned, yet there is something to take
        page.importNow();
        QCOMPARE(wanted.count(), 1);
        const ImportSelection pick = wanted.first().at(1).value<ImportSelection>();
        QCOMPARE(pick.keys, (QSet<QString>{QStringLiteral("timing:track:0:0")}));
        page.finished();
        int card = 0;
        while (page.data(page.index(card, 0), ShareVm::TitleRole).toString() != QStringLiteral("Words"))
            ++card;
        const int node = page.data(page.index(card, 0), ShareVm::NodeIndexRole).toInt();
        page.toggle(node);                           // the album card unticked: nothing is left
        QVERIFY(!page.canGo());
        page.toggle(node);
        QVERIFY(page.canGo());
    }

    void tappingGivesEveryLineItsTimeAndAsksToSaveIt()
    {
        LyricsVm words;
        words.setTrack(QStringLiteral("C:/nowhere/a.mp3"), 7);
        words.setLyrics(parseLyrics(QStringLiteral("first\x0A\x0Asecond")));
        QVERIFY(words.canSync());
        QSignalSpy started(&words, &LyricsVm::syncStarted);
        QSignalSpy ended(&words, &LyricsVm::syncEnded);
        QSignalSpy save(&words, &LyricsVm::saveRequested);
        words.startSync();
        QCOMPARE(started.count(), 1);
        QCOMPARE(words.lines(), (QStringList{QStringLiteral("first"), QStringLiteral("second")}));  // pauses are not tapped
        QCOMPARE(words.currentLine(), -1);   // nothing is bright before the first line begins
        words.setPosition(1000);
        words.mark();
        QCOMPARE(words.currentLine(), 0);    // the tap lights the line that begins now, as in playback
        QVERIFY(!words.canSave());
        words.setPosition(500);       // the track started over: nothing is marked before the line above
        words.mark();
        QCOMPARE(words.marked(), 1);
        words.setPosition(2500);
        words.mark();
        QCOMPARE(words.marked(), 2);
        QVERIFY(words.canSave());
        words.undoMark();
        QCOMPARE(words.marked(), 1);
        words.setPosition(3000);
        words.mark();
        words.saveSync();
        QCOMPARE(save.count(), 1);
        QCOMPARE(save.first().at(0).toLongLong(), qint64(7));
        const QString lrc = save.first().at(1).toString();
        words.saved(7, lrc, false);   // could not be written: the marks stay
        QVERIFY(words.syncing() && words.canSave());
        QVERIFY(words.saveFailed());
        words.saveSync();
        words.saved(7, lrc, true);
        QVERIFY(!words.syncing());
        QVERIFY(words.synced());
        QCOMPARE(words.timeOf(1), qint64(3000));
        QCOMPARE(ended.count(), 1);
    }

    void thePaletteOfACoverIsThreeDarkColoursOfIt()
    {
        QImage picture(40, 40, QImage::Format_RGB32);
        picture.fill(QColor(220, 30, 30));                         // red, with a blue half
        for (int y = 0; y < 40; ++y)
            for (int x = 20; x < 40; ++x)
                picture.setPixelColor(x, y, QColor(20, 40, 210));
        const QStringList colors = CoverPalette::paletteOf(picture);
        QCOMPARE(colors.size(), 3);
        bool red = false, blue = false;
        for (const QString& name : colors) {
            const QColor c(name);
            QVERIFY(c.valueF() <= 0.8f);                           // dark enough to lie behind the player
            red = red || (c.red() > 2 * c.blue());
            blue = blue || (c.blue() > 2 * c.red());
        }
        QVERIFY(red && blue);
        QCOMPARE(CoverPalette::paletteOf(QImage()).size(), 3);     // no picture: neutral greys
    }

    void initTestCase() { qRegisterMetaType<semplice::PlayState>("semplice::PlayState"); }

    // ================================================================ list model
    void theListModelExposesRolesAndCoverUrls()
    {
        LibraryListModel model;
        QSignalSpy counted(&model, &LibraryListModel::countChanged);
        model.setRows(rows(3));
        QCOMPARE(model.rowCount(), 3);
        QCOMPARE(counted.count(), 1);
        const QModelIndex i = model.index(0);
        QCOMPARE(model.data(i, LibraryListModel::TitleRole).toString(), QStringLiteral("Item 1"));
        QCOMPARE(model.data(i, LibraryListModel::OwnerRole).toLongLong(), 101);
        QCOMPARE(model.data(i, LibraryListModel::LetterRole).toString(), QStringLiteral("I"));
        QCOMPARE(model.data(i, LibraryListModel::CoverRole).toString(), QStringLiteral("image://cover/Artists/A%20B/cover.jpg"));
        QVERIFY(model.data(model.index(1), LibraryListModel::CoverRole).toString().isEmpty());
        QCOMPARE(model.idAt(2), 3);
        QCOMPARE(model.idAt(9), 0);
        QVERIFY(model.roleNames().values().contains("itemId"));
    }

    void aCarouselRowKnowsEveryArtistOfItsAlbum()
    {
        LibraryListModel model;
        ListRow row = rows(1).first();
        row.owners = {{7, QStringLiteral("Freddie Dredd")}, {9, QStringLiteral("JAK3")}};
        model.setRows({row, rows(2).last()});
        const QVariantList owners = model.ownersAt(0);
        QCOMPARE(owners.size(), 2);
        QCOMPARE(owners.at(1).toMap().value(QStringLiteral("id")).toLongLong(), 9);
        QCOMPARE(owners.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Freddie Dredd"));
        QVERIFY(model.ownersAt(1).isEmpty());  // a row without artist links falls back to its subtitle
        QVERIFY(model.ownersAt(5).isEmpty());
    }

    // ================================================================ settings: the theme
    void theThemeIsADraftUntilSavedAndAppliesWithoutARestart()
    {
        QTemporaryDir dir;
        SettingsService settings(dir.filePath(QStringLiteral("s.ini")));
        SettingsVm vm(settings);
        QCOMPARE(vm.themes().size(), 3);
        QCOMPARE(vm.theme(), QStringLiteral("true-white"));
        QVERIFY(!vm.darkApplied());
        vm.setTheme(QStringLiteral("dark"));
        QVERIFY(vm.dirty());
        QVERIFY(!vm.darkApplied());  // not saved yet: the program still looks as before
        vm.save();
        QVERIFY(!vm.dirty());
        QVERIFY(vm.darkApplied());
        QVERIFY(!vm.restartNeeded());  // only a new language needs a restart
        QCOMPARE(vm.themeName(), QStringLiteral("Dark"));
        vm.setTheme(QStringLiteral("true-white"));
        vm.reload();  // leaving the page without saving drops the draft
        QCOMPARE(vm.theme(), QStringLiteral("dark"));
    }

    // ================================================================ settings: the update check (the network part is not run here)
    void aKnownNewerVersionLightsTheDotAndTheCheckCanBeSwitchedOff()
    {
        QTemporaryDir dir;
        SettingsService settings(dir.filePath(QStringLiteral("s.ini")));
        QCoreApplication::setApplicationVersion(QStringLiteral("1.2.0"));
        {
            SettingsVm vm(settings);
            QVERIFY(vm.updateCheckEnabled());          // on unless switched off
            QVERIFY(!vm.updateAvailable());
            QVERIFY(vm.updateStatus().isEmpty());
            vm.setUpdateCheckEnabled(false);
            QVERIFY(!vm.updateCheckEnabled());
            vm.checkForUpdatesIfDue();                 // off: nothing is asked (this would otherwise need the network)
            QVERIFY(!vm.updateChecking());
        }
        settings.setUiValue(QStringLiteral("update/latest"), QStringLiteral("1.3.0"));      // what an earlier check found
        {
            SettingsVm vm(settings);
            QVERIFY(!vm.updateCheckEnabled());         // kept
            QVERIFY(vm.updateAvailable());             // the dot is there from the first moment
            QCOMPARE(vm.latestVersion(), QStringLiteral("1.3.0"));
            QVERIFY(vm.updateStatus().contains(QStringLiteral("1.3.0")));
        }
        settings.setUiValue(QStringLiteral("update/latest"), QStringLiteral("1.2.0"));      // the owner has updated since
        QVERIFY(!SettingsVm(settings).updateAvailable());
        QCoreApplication::setApplicationVersion(QString());
    }

    // ================================================================ library view-model
    void tabsViewModesAndSortFollowTheRules()
    {
        QTemporaryDir dir;
        SettingsService settings(dir.filePath(QStringLiteral("s.ini")));
        UiState state(settings);
        {
            LibraryVm vm(state);
            QSignalSpy loads(&vm, &LibraryVm::loadRequested);
            QCOMPARE(vm.tab(), 1);  // artists by default
            QCOMPARE(vm.sortKey(), 1);  // recent
            QVERIFY(!vm.sortAscending());  // newest first
            vm.setReady(true);
            QCOMPARE(loads.count(), 1);
            QCOMPARE(loads.last().at(0).toInt(), 1);

            vm.chooseSort(0);  // alphabetical: starts with the down arrow = A to Z
            QVERIFY(vm.sortAscending());
            QVERIFY(vm.sortDown());
            QCOMPARE(loads.last().at(1).toInt(), 0);
            QCOMPARE(loads.last().at(2).toInt(), 0);
            vm.chooseSort(0);  // choosing the same key again changes nothing
            QVERIFY(vm.sortAscending());
            vm.setSortDown(false);  // the up arrow: Z to A
            QVERIFY(!vm.sortAscending());
            QVERIFY(!vm.sortDown());
            QCOMPARE(loads.last().at(2).toInt(), 1);
            vm.chooseSort(2);  // year does not exist for artists
            QCOMPARE(vm.sortKey(), 0);

            vm.setTab(2);
            QCOMPARE(vm.tab(), 2);
            QCOMPARE(vm.sortKey(), 1);  // the sort of every tab is its own
            QVERIFY(vm.keyAllowed(2));
            vm.chooseSort(2);
            QCOMPARE(vm.sortKey(), 2);
            vm.setViewMode(2);
            QCOMPARE(vm.viewMode(), 2);
            vm.setTab(1);
            QCOMPARE(vm.viewMode(), 0);  // view modes are per tab
        }
        // after a restart: tab and view mode come back, the sort does not
        LibraryVm again(state);
        QCOMPARE(again.tab(), 1);
        again.setTab(2);
        QCOMPARE(again.viewMode(), 2);
        QCOMPARE(again.sortKey(), 1);
    }

    void albumTypeFilterNeverHidesEverything()
    {
        QTemporaryDir dir;
        SettingsService settings(dir.filePath(QStringLiteral("s.ini")));
        UiState state(settings);
        LibraryVm vm(state);
        vm.setTab(2);
        vm.setReady(true);
        QSignalSpy loads(&vm, &LibraryVm::loadRequested);
        QCOMPARE(vm.typeMask(), LibraryVm::kAllTypes);
        vm.toggleType(0);  // hide singles
        QCOMPARE(loads.last().at(3).toInt(), LibraryVm::kAllTypes & ~1);
        for (int t = 1; t <= 5; ++t)
            vm.toggleType(t);  // hiding the last visible type shows everything again
        QCOMPARE(vm.typeMask(), LibraryVm::kAllTypes);
        QCOMPARE(loads.last().at(3).toInt(), 0);  // 0 = no filter
    }

    void rowsArriveForTheRightTabAndCloseClearsThem()
    {
        QTemporaryDir dir;
        SettingsService settings(dir.filePath(QStringLiteral("s.ini")));
        UiState state(settings);
        LibraryVm vm(state);
        vm.setReady(true);
        vm.setRows(1, rows(5));
        QCOMPARE(vm.count(), 5);
        vm.setRows(2, rows(2));
        QCOMPARE(vm.count(), 5);  // the albums list is not the visible one
        vm.setTab(2);
        QCOMPARE(vm.count(), 2);
        vm.setReady(false);
        QCOMPARE(vm.count(), 0);
    }

    // ================================================================ search
    void searchShowsFivePerCategoryAndShowMoreListsAll()
    {
        SearchVm search;
        QSignalSpy asked(&search, &SearchVm::queryRequested);
        search.setText(QStringLiteral("wild"));
        QVERIFY(asked.wait(1000));
        const int token = asked.last().at(1).toInt();

        SearchResults results;
        for (int i = 1; i <= 8; ++i)
            results.albums.top.append({SearchKind::Album, i, QStringLiteral("Album %1").arg(i), 0});
        results.albums.total = 8;
        results.artists.top.append({SearchKind::Artist, 1, QStringLiteral("Artist"), 0});
        results.artists.total = 1;
        search.setResults(results, token + 1);  // an answer for an older query is ignored
        QVERIFY(!search.hasResults());
        search.setResults(results, token);
        QVERIFY(search.hasResults());
        QCOMPARE(static_cast<LibraryListModel*>(search.albums())->count(), 5);
        QCOMPARE(search.total1(), 8);
        QVERIFY(search.canShowMore(SearchVm::Albums));
        QVERIFY(!search.canShowMore(SearchVm::Artists));  // five or fewer: no button
        QCOMPARE(search.total2(), 0);                     // empty categories are omitted by the view
        search.showMore(SearchVm::Albums);
        QCOMPARE(static_cast<LibraryListModel*>(search.albums())->count(), 8);
        QVERIFY(!search.canShowMore(SearchVm::Albums));
    }

    void clearingTheTextClearsTheResultsAndKeepsTheTextOtherwise()
    {
        SearchVm search;
        QSignalSpy asked(&search, &SearchVm::queryRequested);
        search.setText(QStringLiteral("abc"));
        QVERIFY(asked.wait(1000));
        SearchResults results;
        results.tracks.top.append({SearchKind::Track, 1, QStringLiteral("T"), 0});
        results.tracks.total = 1;
        search.setResults(results, asked.last().at(1).toInt());
        QVERIFY(search.hasResults());
        search.setText(QString());
        QVERIFY(!search.hasResults());
        QCOMPARE(search.text(), QString());
    }

    void typingFastAsksOnlyOnce()
    {
        SearchVm search;
        QSignalSpy asked(&search, &SearchVm::queryRequested);
        search.setText(QStringLiteral("a"));
        search.setText(QStringLiteral("ab"));
        search.setText(QStringLiteral("abc"));
        QVERIFY(asked.wait(1000));
        QTest::qWait(300);
        QCOMPARE(asked.count(), 1);
        QCOMPARE(asked.first().at(0).toString(), QStringLiteral("abc"));
    }

    // ================================================================ banners + navigation
    void bannersAreCappedAtThreeAndTranslatedWithPlurals()
    {
        BannerVm banners;
        banners.info(QStringLiteral("tracks_skipped"), 1);
        banners.error(QStringLiteral("folder_not_empty"));
        banners.info(QStringLiteral("tracks_skipped"), 3);
        QCOMPARE(banners.rowCount(), 3);
        banners.error(QStringLiteral("something_else"));  // the generic "Error -1" banner
        QCOMPARE(banners.rowCount(), 3);
        QCOMPARE(banners.data(banners.index(2), BannerVm::TitleRole).toString(), QStringLiteral("Error -1"));
        QCOMPARE(banners.data(banners.index(2), BannerVm::TextRole).toString(), QStringLiteral("Something went wrong."));
        QVERIFY(banners.data(banners.index(2), BannerVm::IsErrorRole).toBool());
        const int id = banners.data(banners.index(0), BannerVm::IdRole).toInt();
        banners.dismiss(id);
        QCOMPARE(banners.rowCount(), 2);
    }

    void navigationPublishesThePageAndTheArrows()
    {
        NavigationVm nav;
        QSignalSpy changed(&nav, &NavigationVm::pageChanged);
        QVERIFY(!nav.canBack());
        nav.open(NavigationVm::Artist, 7);
        QCOMPARE(nav.kind(), static_cast<int>(NavigationVm::Artist));
        QCOMPARE(nav.pageId(), 7);
        QVERIFY(nav.canBack());
        nav.open(NavigationVm::Artist, 7);  // same page: nothing happens
        QCOMPARE(changed.count(), 1);
        nav.back();
        QCOMPARE(nav.kind(), static_cast<int>(NavigationVm::Home));
        QVERIFY(nav.canForward());
        nav.forward();
        QCOMPARE(nav.pageId(), 7);
        nav.home();
        QCOMPARE(nav.kind(), 0);
    }

    // ================================================================ player + queue view-models
    void thePlayerFormatsHeaderCoverAndTargets()
    {
        FakeAudioBackend backend;
        FakeCatalog catalog;
        FakeStore store;
        StepClock clock;
        FakeSettings settings;
        for (int i = 1; i <= 3; ++i)
            catalog.add(i);
        PlaybackService service({backend, catalog, store, clock, nullptr, &settings, 1});
        PlayerVm player;
        player.setVolumeSource(&settings);
        QueueVm queue;
        player.attach(&service);
        queue.attach(&service, &catalog);
        QVERIFY(!player.hasTrack());
        QVERIFY(!player.canNext());
        QCOMPARE(player.title(), QStringLiteral("Nothing is playing"));

        PlayRequest request;
        QueueGroup group;
        group.origin = {OriginKind::Discography, 9, QStringLiteral("The Band")};
        for (int i = 1; i <= 3; ++i)
            group.tracks.append({TrackId(i), 5, ContainerKind::Album});
        request.groups = {group};
        request.afterEnd = AfterEnd::Stop;
        QVERIFY(service.play(request));
        QVERIFY(player.hasTrack());
        QVERIFY(player.playing());
        QCOMPARE(player.headerText(), QStringLiteral("The Band"));
        QVERIFY(player.headerIsDiscography());
        QCOMPARE(player.headerKind(), static_cast<int>(NavigationVm::Artist));
        QCOMPARE(player.headerId(), 9);
        QCOMPARE(player.title(), QStringLiteral("Track 1"));
        QVERIFY(player.coverUrl().isEmpty());  // no cover anywhere: the placeholder
        QVERIFY(player.canNext());
        QVERIFY(!player.canPrevious());

        // queue view-model: current, next; the popup lists the whole group
        QVERIFY(queue.hasCurrent());
        QVERIFY(!queue.hasPrevious());
        QCOMPARE(queue.nextTitle(), QStringLiteral("Track 2"));
        QCOMPARE(queue.count(), 3);
        QCOMPARE(queue.currentRow(), 0);
        queue.playRow(2);
        QCOMPARE(player.title(), QStringLiteral("Track 3"));
        QCOMPARE(queue.previousTitle(), QStringLiteral("Track 1"));
        QVERIFY(queue.data(queue.index(2), QueueVm::IsCurrentRole).toBool());
        queue.playPrevious();  // no 5-second rule when clicking the previous track
        QCOMPARE(player.title(), QStringLiteral("Track 1"));

        // volume
        player.setVolume(0.8);
        QCOMPARE(settings.m_volume, 0.8);
        player.toggleMute();
        QVERIFY(player.muted());
        player.setVolume(0.3);  // moving the slider while muted un-mutes
        QVERIFY(!player.muted());
        player.cycleRepeat();
        QCOMPARE(player.repeat(), 1);
        player.cycleRepeat();
        QCOMPARE(player.repeat(), 2);
        player.cycleRepeat();
        QCOMPARE(player.repeat(), 0);
        player.toggleShuffle();
        QVERIFY(player.shuffle());

        player.attach(nullptr);
        QVERIFY(!player.hasTrack());
        QCOMPARE(player.volume(), 0.3);  // without a library the settings still hold the level
    }
};

QTEST_GUILESS_MAIN(TstUiModels)
#include "tst_ui_models.moc"
