#include "ukulele.h"

#include <QHash>

namespace Ukulele {

namespace {

// Standard beginner shapes, each checked to contain exactly its chord's notes (see the
// ukuleleShapesMatchTheirChords test). A ukulele can't put a chosen note in the bass (its
// G string is tuned high), so slash chords use the shape of the chord before the slash.
// Not covered: G6/4, whose guitar voicing has five distinct notes and doesn't reduce to a
// four-string shape that's distinguishable from Cmaj7.
const QHash<QString, Shape> &table()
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
        {QStringLiteral("Em7"), {{0, 2, 0, 2}, {0, 1, 0, 2}}},
        {QStringLiteral("F"), {{2, 0, 1, 0}, {2, 0, 1, 0}}},
        {QStringLiteral("F#mb6b9"), {{0, 2, 2, 0}, {0, 1, 2, 0}}}, // without the fifth, as the song's guitar shape
        {QStringLiteral("Fmaj7"), {{2, 4, 1, 3}, {2, 4, 1, 3}}},
        {QStringLiteral("Fmaj7sus2"), {{0, 4, 1, 3}, {0, 4, 1, 3}}}, // Fmaj7 with the G string open
        {QStringLiteral("G"), {{0, 2, 3, 2}, {0, 1, 3, 2}}},
        {QStringLiteral("G7"), {{0, 2, 1, 2}, {0, 2, 1, 3}}},
    };
    return table;
}

// Movable shapes, named after the open chord each one moves up from (at f = 0)
const QList<ChordShapes::Template> &templates()
{
    constexpr int C = 0, Cs = 1, D = 2, E = 4, F = 5, G = 7, A = 9, As = 10, B = 11;
    static const QList<ChordShapes::Template> shapes = {
        {QString(), A, {2, 1, 0, 0}, {3, 2, 1, 1}},
        {QString(), C, {0, 0, 0, 3}, {1, 1, 1, 4}},
        {QString(), D, {2, 2, 2, 0}, {2, 3, 4, 1}},
        {QString(), F, {2, 0, 1, 0}, {3, 1, 2, 1}},
        {QString(), G, {0, 2, 3, 2}, {1, 2, 4, 3}},
        {QStringLiteral("m"), A, {2, 0, 0, 0}, {3, 1, 1, 1}},
        {QStringLiteral("m"), C, {0, 3, 3, 3}, {1, 3, 3, 3}},
        {QStringLiteral("m"), D, {2, 2, 1, 0}, {3, 4, 2, 1}},
        {QStringLiteral("m"), G, {0, 2, 3, 1}, {1, 3, 4, 2}},
        {QStringLiteral("7"), A, {0, 1, 0, 0}, {1, 2, 1, 1}},
        {QStringLiteral("7"), C, {0, 0, 0, 1}, {1, 1, 1, 2}},
        {QStringLiteral("7"), E, {1, 2, 0, 2}, {2, 3, 1, 4}},
        {QStringLiteral("7"), G, {0, 2, 1, 2}, {1, 3, 2, 4}},
        {QStringLiteral("m7"), A, {0, 0, 0, 0}, {1, 1, 1, 1}},
        {QStringLiteral("m7"), Cs, {1, 1, 0, 2}, {2, 3, 1, 4}}, // Dm7 at fret 1
        {QStringLiteral("m7"), E, {0, 2, 0, 2}, {1, 2, 1, 3}},
        {QStringLiteral("m7"), G, {0, 2, 1, 1}, {1, 3, 2, 2}},
        {QStringLiteral("maj7"), A, {1, 1, 0, 0}, {2, 3, 1, 1}},
        {QStringLiteral("maj7"), C, {0, 0, 0, 2}, {1, 1, 1, 3}},
        {QStringLiteral("maj7"), E, {1, 3, 0, 2}, {2, 4, 1, 3}}, // Fmaj7 at fret 1
        {QStringLiteral("maj7"), G, {0, 2, 2, 2}, {1, 3, 3, 3}},
        {QStringLiteral("6"), C, {0, 0, 0, 0}, {1, 1, 1, 1}},
        {QStringLiteral("6"), G, {0, 2, 0, 2}, {1, 2, 1, 3}},
        {QStringLiteral("sus2"), C, {0, 2, 3, 3}, {1, 2, 3, 4}},
        {QStringLiteral("sus2"), D, {2, 2, 0, 0}, {2, 3, 1, 1}},
        {QStringLiteral("sus2"), G, {0, 2, 3, 0}, {1, 2, 3, 1}},
        {QStringLiteral("sus4"), A, {2, 2, 0, 0}, {2, 3, 1, 1}},
        {QStringLiteral("sus4"), C, {0, 0, 1, 3}, {1, 1, 2, 4}},
        {QStringLiteral("sus4"), D, {0, 2, 3, 0}, {1, 2, 3, 1}},
        {QStringLiteral("sus4"), G, {0, 2, 3, 3}, {1, 2, 3, 4}},
        {QStringLiteral("7sus4"), A, {0, 2, 0, 0}, {1, 2, 1, 1}},
        {QStringLiteral("7sus4"), G, {0, 2, 1, 3}, {1, 3, 2, 4}},
        {QStringLiteral("add9"), C, {0, 2, 0, 3}, {1, 2, 1, 4}},
        {QStringLiteral("add9"), F, {0, 0, 1, 0}, {1, 1, 2, 1}},
        {QStringLiteral("add11"), D, {0, 2, 2, 0}, {1, 3, 4, 1}},
        {QStringLiteral("dim"), As, {3, 1, 0, 1}, {4, 2, 1, 3}}, // Bdim at fret 1
        {QStringLiteral("m7b5"), G, {0, 1, 1, 1}, {1, 2, 3, 4}}, // Am7b5 at fret 2
        {QStringLiteral("m7b5"), B, {4, 2, 1, 0}, {4, 3, 2, 1}},
    };
    return shapes;
}

}

const ChordShapes::Library &library()
{
    static const ChordShapes::Library lib(table(), templates());
    return lib;
}

std::optional<Shape> shape(const QString &chord)
{
    return library().shape(chord);
}

}
