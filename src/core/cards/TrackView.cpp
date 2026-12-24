#include "core/cards/TrackView.h"

#include <algorithm>

namespace semplice {

QList<int> arrangeTracks(const QList<TrackRow>& rows, const TrackViewSettings& settings)
{
    const quint32 mask = settings.typeMask == 0 ? TrackViewSettings::kAllTypes : settings.typeMask;
    QList<int> shown;
    for (int i = 0; i < rows.size(); ++i)
        if ((mask & (1u << rows.at(i).albumType)) != 0)
            shown.append(i);

    const bool down = settings.sortDown;
    auto text = [&](const QString& a, const QString& b) { return a.compare(b, Qt::CaseInsensitive); };
    auto before = [&](int x, int y) {
        const TrackRow& a = rows.at(x);
        const TrackRow& b = rows.at(y);
        int c = 0;
        switch (settings.sortKey) {
        case TrackViewSettings::Alphabetical:
            c = text(a.title, b.title);
            break;
        case TrackViewSettings::Artist:
            c = text(a.artistsText(), b.artistsText());
            if (c == 0)
                c = text(a.title, b.title);
            break;
        case TrackViewSettings::Year:
            if ((a.year == 0) != (b.year == 0))
                return b.year == 0;   // a track without a year comes last whatever the direction
            c = a.year == b.year ? 0 : (a.year > b.year ? -1 : 1);   // newest first
            break;
        default:
            c = a.position == b.position ? 0 : (a.position < b.position ? -1 : 1);
            break;
        }
        if (c != 0)
            return down ? c < 0 : c > 0;
        return a.position < b.position;   // equal: as the playlist has them
    };
    std::stable_sort(shown.begin(), shown.end(), before);
    return shown;
}

}  // namespace semplice
