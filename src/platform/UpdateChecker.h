#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>

class QNetworkReply;

namespace semplice::platform {

// Asks GitHub for the latest release of Semplice (docs/DECISIONS.md, 1.2). One request at a time; nothing is sent but the request
// itself (the address of the repository and the name "Semplice/<version>"). The answer is read by core/update/UpdateCheck.
class UpdateChecker : public QObject {
    Q_OBJECT
public:
    explicit UpdateChecker(QObject* parent = nullptr);

    static QString releasesApiUrl();
    bool running() const { return !m_reply.isNull(); }
    void check(const QString& currentVersion);

signals:
    // ok: GitHub answered with a release (the version and its page); not ok: no answer, or one that was not understood
    void finished(bool ok, const QString& version, const QString& url);

private:
    QNetworkAccessManager m_net;
    QPointer<QNetworkReply> m_reply;
};

}  // namespace semplice::platform
