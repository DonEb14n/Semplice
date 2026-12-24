#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace semplice {

// What was dropped on the player, cut into the albums / playlists to be added one by one (1.2): every folder that holds music
// directly is a batch of its own, so a folder of albums is not read as one big album. The disc folders of an album ("CD 1",
// "Disc 2", ...) belong to the folder above them. Files that were dropped as files make one batch, which comes first; the
// others follow in the order of their folders (numbers count as numbers). Nothing but music is listed. Fewer than two batches
// means there is nothing to split.
QList<QStringList> splitImportBatches(const QStringList& paths);

}  // namespace semplice
