#include "core/services/ImportBatches.h"

#include "core/tags/TagService.h"

#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

namespace semplice {

namespace {

bool isDiscFolder(const QString& name)
{
    static const QRegularExpression disc(QStringLiteral("^(cd|disc|disk|диск)\\s*[-_.]?\\s*\\d+\\b"), QRegularExpression::CaseInsensitiveOption);
    return disc.match(name.trimmed()).hasMatch();
}

}  // namespace

QList<QStringList> splitImportBatches(const QStringList& paths)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    auto sorted = [&](QStringList list) {
        std::sort(list.begin(), list.end(), [&](const QString& a, const QString& b) { return collator.compare(a, b) < 0; });
        return list;
    };

    QSet<QString> seen;
    auto fresh = [&](const QFileInfo& info) {
        if (!info.isFile() || !TagService::isSupportedExtension(info.suffix()))
            return false;
        const QString canonical = info.canonicalFilePath().toLower();
        if (canonical.isEmpty() || seen.contains(canonical))
            return false;
        seen.insert(canonical);
        return true;
    };

    QStringList loose;
    QMap<QString, QStringList> folders;   // the folder that is the batch -> its files

    // a folder with music: the music is its batch, or (a disc folder) its parent's
    auto walk = [&](auto&& self, const QString& dirPath) -> void {
        const QDir dir(dirPath);
        QStringList own;
        for (const QFileInfo& f : dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot))
            if (fresh(f))
                own << f.absoluteFilePath();
        if (!own.isEmpty()) {
            QString owner = dir.absolutePath();
            if (isDiscFolder(dir.dirName())) {
                QDir parent(owner);
                if (parent.cdUp())
                    owner = parent.absolutePath();
            }
            folders[owner] += own;
        }
        for (const QFileInfo& sub : dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot))
            self(self, sub.absoluteFilePath());
    };

    for (const QString& p : paths) {
        const QFileInfo info(p);
        if (info.isDir())
            walk(walk, info.absoluteFilePath());
        else if (fresh(info))
            loose << info.absoluteFilePath();
    }

    QList<QStringList> batches;
    if (!loose.isEmpty())
        batches.append(sorted(loose));
    QStringList keys = folders.keys();
    std::sort(keys.begin(), keys.end(), [&](const QString& a, const QString& b) { return collator.compare(a, b) < 0; });
    for (const QString& key : std::as_const(keys))
        batches.append(sorted(folders.value(key)));
    return batches;
}

}  // namespace semplice
