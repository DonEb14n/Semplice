#include "ui/CoverPalette.h"

#include "ui/CoverImageProvider.h"

#include <QColor>
#include <QCoreApplication>
#include <QHash>
#include <QPointer>
#include <QThreadPool>

#include <algorithm>
#include <cmath>

namespace semplice {

namespace {

QStringList neutral()
{
    return {QStringLiteral("#2a2a2e"), QStringLiteral("#3a3a40"), QStringLiteral("#1e1e22")};
}

// a background must stay dark enough for what lies on it
QColor darkened(const QColor& c)
{
    float h = 0, s = 0, v = 0;
    c.getHsvF(&h, &s, &v);
    return QColor::fromHsvF(h < 0 ? 0 : h, std::min(s, 0.85f), std::clamp(v, 0.16f, 0.52f));
}

}  // namespace

CoverPalette::CoverPalette(CoverImageProvider* provider, QObject* parent) : QObject(parent), m_provider(provider), m_colors(neutral()) {}

QStringList CoverPalette::paletteOf(const QImage& picture)
{
    if (picture.isNull())
        return neutral();
    const QImage small = picture.scaled(48, 48, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGB32);
    struct Bin {
        double weight = 0, r = 0, g = 0, b = 0;
    };
    QHash<int, Bin> bins;
    for (int y = 0; y < small.height(); ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(small.constScanLine(y));
        for (int x = 0; x < small.width(); ++x) {
            const QColor c(line[x]);
            const double w = 0.25 + c.hsvSaturationF();   // colour counts for more than grey
            Bin& bin = bins[((c.red() >> 4) << 8) | ((c.green() >> 4) << 4) | (c.blue() >> 4)];
            bin.weight += w;
            bin.r += c.red() * w;
            bin.g += c.green() * w;
            bin.b += c.blue() * w;
        }
    }
    QList<std::pair<double, int>> order;
    for (auto it = bins.cbegin(); it != bins.cend(); ++it)
        order.append({it.value().weight, it.key()});
    std::sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });

    QList<QColor> chosen;
    for (const auto& entry : std::as_const(order)) {
        const Bin& bin = bins[entry.second];
        const QColor c(static_cast<int>(bin.r / bin.weight), static_cast<int>(bin.g / bin.weight), static_cast<int>(bin.b / bin.weight));
        const bool different = std::all_of(chosen.cbegin(), chosen.cend(), [&](const QColor& o) {
            return std::abs(o.red() - c.red()) + std::abs(o.green() - c.green()) + std::abs(o.blue() - c.blue()) > 90;
        });
        if (different)
            chosen.append(c);
        if (chosen.size() == 3)
            break;
    }
    QStringList out;
    for (const QColor& c : std::as_const(chosen))
        out << darkened(c).name();
    // a picture of one colour: shades of it
    while (!out.isEmpty() && out.size() < 3)
        out << QColor(out.last()).lighter(out.size() == 1 ? 140 : 60).name();
    return out.isEmpty() ? neutral() : out;
}

void CoverPalette::show(const QString& coverUrl)
{
    if (coverUrl == m_url)
        return;
    m_url = coverUrl;
    const int generation = ++m_generation;
    const QString prefix = QStringLiteral("image://cover/");
    if (!coverUrl.startsWith(prefix) || !m_provider) {
        apply(generation, neutral());
        return;
    }
    const QString id = coverUrl.mid(prefix.size());
    CoverImageProvider* provider = m_provider;
    const QPointer<CoverPalette> self(this);
    QThreadPool::globalInstance()->start([provider, id, self, generation] {
        const QStringList colors = paletteOf(provider->load(id, QSize(96, 96)));
        QMetaObject::invokeMethod(qApp, [self, generation, colors] {
            if (self)
                self->apply(generation, colors);
        }, Qt::QueuedConnection);
    });
}

void CoverPalette::apply(int generation, const QStringList& colors)
{
    if (generation != m_generation || colors == m_colors)
        return;
    m_colors = colors;
    emit colorsChanged();
}

}  // namespace semplice
