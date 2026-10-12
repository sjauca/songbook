#include "ukulele.h"

#include <QHash>

namespace Ukulele {

namespace {

// Standard beginner shapes, each checked to contain exactly its chord's notes (see the
// ukuleleShapesMatchTheirChords test). A ukulele can't put a chosen note in the bass (its
// G string is tuned high), so slash chords use the shape of the chord before the slash.
// Not covered: G6/4, whose guitar voicing has five distinct notes and doesn't reduce to a
// four-string shape that's distinguishable from Cmaj7.
const QHash<QString, Shape> &shapes()
{
    static const QHash<QString, Shape> table = {
        {QStringLiteral("A"), {{2, 1, 0, 0}, {2, 1, 0, 0}}},
        {QStringLiteral("A7"), {{0, 1, 0, 0}, {0, 1, 0, 0}}},
        {QStringLiteral("Am"), {{2, 0, 0, 0}, {2, 0, 0, 0}}},
        {QStringLiteral("Am7"), {{0, 0, 0, 0}, {0, 0, 0, 0}}},
        {QStringLiteral("Asus2"), {{2, 4, 0, 2}, {1, 3, 0, 2}}},
        {QStringLiteral("B"), {{4, 3, 2, 2}, {3, 2, 1, 1}}},
        {QStringLiteral("B7"), {{2, 3, 2, 2}, {1, 2, 1, 1}}},
        {QStringLiteral("Bm"), {{4, 2, 2, 2}, {3, 1, 1, 1}}},
        {QStringLiteral("C"), {{0, 0, 0, 3}, {0, 0, 0, 3}}},
        {QStringLiteral("C/G"), {{0, 0, 0, 3}, {0, 0, 0, 3}}},
        {QStringLiteral("C#m"), {{1, 1, 0, 4}, {1, 1, 0, 4}}},
        {QStringLiteral("Cmaj7"), {{0, 0, 0, 2}, {0, 0, 0, 2}}},
        {QStringLiteral("D"), {{2, 2, 2, 0}, {1, 2, 3, 0}}},
        {QStringLiteral("D/F#"), {{2, 2, 2, 0}, {1, 2, 3, 0}}},
        {QStringLiteral("D/G"), {{0, 2, 2, 0}, {0, 1, 2, 0}}},
        {QStringLiteral("Dadd11/F#"), {{0, 2, 2, 0}, {0, 1, 2, 0}}},
        {QStringLiteral("Dm"), {{2, 2, 1, 0}, {2, 3, 1, 0}}},
        {QStringLiteral("Dm7"), {{2, 2, 1, 3}, {2, 3, 1, 4}}},
        {QStringLiteral("E"), {{4, 4, 4, 2}, {2, 3, 4, 1}}},
        {QStringLiteral("Em"), {{0, 4, 3, 2}, {0, 3, 2, 1}}},
        {QStringLiteral("Em/G"), {{0, 4, 3, 2}, {0, 3, 2, 1}}},
        // The bundled guitar diagrams include "EmG"; treated as Em/G
        {QStringLiteral("EmG"), {{0, 4, 3, 2}, {0, 3, 2, 1}}},
        {QStringLiteral("Em7"), {{0, 2, 0, 2}, {0, 1, 0, 2}}},
        {QStringLiteral("F"), {{2, 0, 1, 0}, {2, 0, 1, 0}}},
        {QStringLiteral("Fmaj7"), {{2, 4, 1, 3}, {2, 4, 1, 3}}},
        {QStringLiteral("G"), {{0, 2, 3, 2}, {0, 1, 3, 2}}},
        {QStringLiteral("G7"), {{0, 2, 1, 2}, {0, 2, 1, 3}}},
    };
    return table;
}

}

std::optional<Shape> shape(const QString &chord)
{
    const auto it = shapes().constFind(chord);
    if (it == shapes().constEnd())
        return std::nullopt;
    return *it;
}

}
