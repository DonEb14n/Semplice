#pragma once

#include <QImage>
#include <QObject>
#include <QStringList>

namespace semplice {

class CoverImageProvider;

// The colours of the playing cover, for the background of the full-screen player: three dark shades of the colours that
// stand out in the picture. The picture is read and counted on a pool thread.
class CoverPalette : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList colors READ colors NOTIFY colorsChanged FINAL)   // always three, "#rrggbb"
public:
    explicit CoverPalette(CoverImageProvider* provider, QObject* parent = nullptr);

    QStringList colors() const { return m_colors; }
    // `coverUrl` as the player gives it ("image://cover/..."); empty or unreadable gives the neutral greys
    Q_INVOKABLE void show(const QString& coverUrl);

    // the three colours of a picture: the most frequent clearly different ones, vivid ones first, darkened
    static QStringList paletteOf(const QImage& picture);

signals:
    void colorsChanged();

private:
    void apply(int generation, const QStringList& colors);

    CoverImageProvider* m_provider;
    QStringList m_colors;
    QString m_url;
    int m_generation = 0;
};

}  // namespace semplice
