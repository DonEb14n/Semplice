#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace semplice {

// The update check (1.2): Semplice asks GitHub for the latest release of its repository, at most once a day (and when the owner
// asks in the settings). It never downloads or installs anything: it only tells that a newer version exists and where it is.
struct ReleaseInfo {
    QString version;   // "1.3.0" (a leading "v" is dropped)
    QString url;       // the page of the release
};

// The answer of GitHub's "latest release" call: { "tag_name": "v1.3.0", "html_url": "...", ... }. Nothing for anything else, and for a
// draft or a pre-release.
std::optional<ReleaseInfo> parseLatestRelease(const QByteArray& json);

// -1, 0, 1 by the numbers of the two versions ("1.10" is above "1.9", "1.2" equals "1.2.0"). Text after the numbers ("-beta") puts a
// version below the plain one.
int compareVersions(const QString& a, const QString& b);
bool isNewer(const QString& latest, const QString& current);

// Once a day: the last successful check is 24 hours ago or more (or was never, or lies in the future).
bool updateCheckDue(qint64 lastCheckMs, qint64 nowMs);

}  // namespace semplice
