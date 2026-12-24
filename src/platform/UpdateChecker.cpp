#include "platform/UpdateChecker.h"

#include "core/update/UpdateCheck.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace semplice::platform {

UpdateChecker::UpdateChecker(QObject* parent) : QObject(parent) {}

QString UpdateChecker::releasesApiUrl()
{
    return QStringLiteral("https://api.github.com/repos/DonEb14n/Semplice/releases/latest");
}

void UpdateChecker::check(const QString& currentVersion)
{
    if (running())
        return;
    QNetworkRequest request{QUrl(releasesApiUrl())};
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Semplice/%1").arg(currentVersion));
    request.setTransferTimeout(10000);   // a slow or absent connection must not hang about
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply* reply = m_net.get(request);
    m_reply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit finished(false, {}, {});
            return;
        }
        const auto release = parseLatestRelease(reply->read(1 << 20));   // a release is a few KB: anything bigger is not read
        if (release)
            emit finished(true, release->version, release->url);
        else
            emit finished(false, {}, {});
    });
}

}  // namespace semplice::platform
