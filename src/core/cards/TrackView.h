#pragma once

#include "core/cards/CardQueries.h"

#include <QList>

namespace semplice {

// How a list of tracks (the table of a playlist) is shown: sorted and filtered the way the Albums tab of the library is (UI doc p.10),
// adapted to tracks: the filter is the type of the album a track belongs to, "Year" is the year of that album.
struct TrackViewSettings {
    enum SortKey { PlaylistOrder = 0, Alphabetical = 1, Artist = 2, Year = 3 };
    static constexpr quint32 kAllTypes = 0x3F;   // one bit per AlbumType

    int sortKey = PlaylistOrder;
    bool sortDown = true;               // PlaylistOrder: as it is; Alphabetical / Artist: A to Z; Year: newest first
    quint32 typeMask = kAllTypes;       // the album types that are shown

    bool isDefault() const { return sortKey == PlaylistOrder && sortDown && typeMask == kAllTypes; }
    bool operator==(const TrackViewSettings&) const = default;
};

// The rows to show, as indexes into `rows`, in the order to show them. Tracks of the same value keep the order of the playlist;
// tracks without a year come last in both directions. A mask of nothing shows everything.
QList<int> arrangeTracks(const QList<TrackRow>& rows, const TrackViewSettings& settings);

}  // namespace semplice
