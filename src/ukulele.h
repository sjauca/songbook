#pragma once

#include <QList>
#include <QString>

#include <optional>

namespace Ukulele {

// A chord shape on a ukulele in standard GCEA tuning. Both lists have one entry per string,
// in the order G, C, E, A (the order they appear left to right on a chord diagram).
struct Shape
{
    QList<int> frets;   // 0 = open string, -1 = not played
    QList<int> fingers; // 0 = no finger; 1 index to 4 little. The same finger on the same fret
                        // across several strings is a barre.
};

// The shape for a chord as written in the lyrics (e.g. "Am", "D/F#"), or nothing if there
// isn't one. Covers the same chords as the bundled guitar diagrams.
std::optional<Shape> shape(const QString &chord);

}
