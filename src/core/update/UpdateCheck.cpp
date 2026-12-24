#include "core/update/UpdateCheck.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QRegularExpression>
#include <QUrl>

namespace semplice {

namespace {

constexpr qint64 kDayMs = 24LL * 60 * 60 * 1000;

struct Parsed {
    QList<int> numbers;
    bool preRelease = false;   // "1.3-beta" is below "1.3"
};

Parsed parse(QString text)
{
    text = text.trimmed();
    if (text.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
        text.remove(0, 1);
    Parsed out;
    static const QRegularExpression numbers(QStringLiteral("^(\\d+(?:\\.\\d+)*)(.*)$"));
    const auto m = numbers.match(text);
    if (!m.hasMatch())
        return out;
    for (const QString& n : m.captured(1).split(QLatin1Char('.')))
        out.numbers.append(n.toInt());
    out.preRelease = !m.captured(2).trimmed().isEmpty();
    return out;
}

}  // namespace

int compareVersions(const QString& a, const QString& b)
{
    const Parsed x = parse(a);
    const Parsed y = parse(b);
    const int n = static_cast<int>(std::max(x.numbers.size(), y.numbers.size()));
    for (int i = 0; i < n; ++i) {
        const int p = i < x.numbers.size() ? x.numbers.at(i) : 0;
        const int q = i < y.numbers.size() ? y.numbers.at(i) : 0;
        if (p != q)
            return p < q ? -1 : 1;
    }
    if (x.preRelease != y.preRelease)
        return x.preRelease ? -1 : 1;
    return 0;
}

bool isNewer(const QString& latest, const QString& current)
{
    return !parse(latest).numbers.isEmpty() && compareVersions(latest, current) > 0;
}

std::optional<ReleaseInfo> parseLatestRelease(const QByteArray& json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject())
        return std::nullopt;
    const QJsonObject o = doc.object();
    if (o.value(QStringLiteral("draft")).toBool() || o.value(QStringLiteral("prerelease")).toBool())
        return std::nullopt;
    QString tag = o.value(QStringLiteral("tag_name")).toString().trimmed();
    if (tag.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
        tag.remove(0, 1);
    if (parse(tag).numbers.isEmpty())
        return std::nullopt;
    ReleaseInfo info;
    info.version = tag;
    // only a page on github.com is offered to the user; anything else in the answer is ignored
    const QUrl page(o.value(QStringLiteral("html_url")).toString());
    info.url = (page.scheme() == QLatin1String("https") && page.host() == QLatin1String("github.com")) ? page.toString()
                                                                                                         : QStringLiteral("https://github.com/DonEb14n/Semplice/releases");
    return info;
}

bool updateCheckDue(qint64 lastCheckMs, qint64 nowMs)
{
    return lastCheckMs <= 0 || lastCheckMs > nowMs || nowMs - lastCheckMs >= kDayMs;
}

}  // namespace semplice
