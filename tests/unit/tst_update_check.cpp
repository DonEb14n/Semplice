#include "core/update/UpdateCheck.h"

#include <QtTest>

using namespace semplice;

// 1.2: the daily update check (the network part is not tested here: it only asks GitHub and hands the answer to these).
class TstUpdateCheck : public QObject {
    Q_OBJECT

private slots:
    void versionsAreComparedByTheirNumbers()
    {
        QVERIFY(isNewer(QStringLiteral("1.3.0"), QStringLiteral("1.2.0")));
        QVERIFY(isNewer(QStringLiteral("v1.10"), QStringLiteral("1.9.5")));      // 10 is above 9
        QVERIFY(isNewer(QStringLiteral("1.2.1"), QStringLiteral("1.2")));
        QVERIFY(!isNewer(QStringLiteral("1.2"), QStringLiteral("1.2.0")));        // the same
        QVERIFY(!isNewer(QStringLiteral("1.1.9"), QStringLiteral("1.2.0")));
        QVERIFY(!isNewer(QStringLiteral("1.3-beta"), QStringLiteral("1.3.0")));   // a pre-release is below the release
        QVERIFY(isNewer(QStringLiteral("1.3"), QStringLiteral("1.3-beta")));
        QVERIFY(!isNewer(QStringLiteral("nightly"), QStringLiteral("1.2.0")));    // not a version: never "newer"
        QVERIFY(!isNewer(QString(), QStringLiteral("1.2.0")));
        QCOMPARE(compareVersions(QStringLiteral("2"), QStringLiteral("1.99.99")), 1);
    }

    void theAnswerOfGitHubIsReadCarefully()
    {
        const auto ok = parseLatestRelease("{\"tag_name\":\"v1.3.0\",\"html_url\":\"https://github.com/DonEb14n/Semplice/releases/tag/v1.3.0\",\"draft\":false}");
        QVERIFY(ok.has_value());
        QCOMPARE(ok->version, QStringLiteral("1.3.0"));
        QCOMPARE(ok->url, QStringLiteral("https://github.com/DonEb14n/Semplice/releases/tag/v1.3.0"));
        // a link that does not lead to github.com is not passed on
        const auto odd = parseLatestRelease("{\"tag_name\":\"1.4\",\"html_url\":\"https://evil.example/download\"}");
        QVERIFY(odd.has_value());
        QVERIFY(odd->url.startsWith(QStringLiteral("https://github.com/")));
        QVERIFY(!parseLatestRelease("{\"tag_name\":\"v2.0\",\"draft\":true}"));
        QVERIFY(!parseLatestRelease("{\"tag_name\":\"v2.0\",\"prerelease\":true}"));
        QVERIFY(!parseLatestRelease("{\"message\":\"Not Found\"}"));
        QVERIFY(!parseLatestRelease("{\"tag_name\":\"latest\"}"));
        QVERIFY(!parseLatestRelease("not json"));
        QVERIFY(!parseLatestRelease("[]"));
    }

    void aCheckIsDueOncePerDay()
    {
        const qint64 day = 24LL * 3600 * 1000;
        const qint64 now = 1'800'000'000'000;
        QVERIFY(updateCheckDue(0, now));                  // never checked
        QVERIFY(!updateCheckDue(now - day + 1000, now));
        QVERIFY(updateCheckDue(now - day, now));
        QVERIFY(updateCheckDue(now + 5000, now));         // a clock that went backwards must not stop the checks for good
    }
};

QTEST_GUILESS_MAIN(TstUpdateCheck)
#include "tst_update_check.moc"
