#include "guitar.h"

namespace Guitar {

namespace {

constexpr int x = -1;

// Open shapes, each checked to sound exactly its chord's notes (see the
// guitarShapesMatchTheirChords test). The first 28 replace the bundled diagram images; where an
// image showed a different chord from its name (C/G, D/G, Em/G), the shape here is the named
// chord. G6/4 is the image's shape as it was.
const QHash<QString, Shape> &table()
{
    static const QHash<QString, Shape> shapes = {
        {QStringLiteral("A"), {{x, 0, 2, 2, 2, 0}, {0, 0, 1, 2, 3, 0}}},
        {QStringLiteral("A7"), {{x, 0, 2, 0, 2, 0}, {0, 0, 2, 0, 3, 0}}},
        {QStringLiteral("Am"), {{x, 0, 2, 2, 1, 0}, {0, 0, 2, 3, 1, 0}}},
        {QStringLiteral("Am7"), {{x, 0, 2, 0, 1, 0}, {0, 0, 2, 0, 1, 0}}},
        {QStringLiteral("Asus2"), {{x, 0, 2, 2, 0, 0}, {0, 0, 2, 3, 0, 0}}},
        {QStringLiteral("Asus4"), {{x, 0, 2, 2, 3, 0}, {0, 0, 1, 2, 3, 0}}},
        {QStringLiteral("B"), {{x, 2, 4, 4, 4, 2}, {0, 1, 3, 3, 3, 1}}},
        {QStringLiteral("B7"), {{x, 2, 1, 2, 0, 2}, {0, 2, 1, 3, 0, 4}}},
        {QStringLiteral("Bm"), {{x, 2, 4, 4, 3, 2}, {0, 1, 3, 4, 2, 1}}},
        {QStringLiteral("C"), {{x, 3, 2, 0, 1, 0}, {0, 3, 2, 0, 1, 0}}},
        {QStringLiteral("C/G"), {{3, 3, 2, 0, 1, 0}, {3, 4, 2, 0, 1, 0}}},
        {QStringLiteral("C7"), {{x, 3, 2, 3, 1, 0}, {0, 3, 2, 4, 1, 0}}},
        {QStringLiteral("Cadd9"), {{x, 3, 2, 0, 3, 0}, {0, 2, 1, 0, 3, 0}}},
        {QStringLiteral("Cmaj7"), {{x, 3, 2, 0, 0, 0}, {0, 3, 2, 0, 0, 0}}},
        {QStringLiteral("Csus4"), {{x, 3, 3, 0, 1, 1}, {0, 3, 4, 0, 1, 1}}},
        {QStringLiteral("D"), {{x, x, 0, 2, 3, 2}, {0, 0, 0, 1, 3, 2}}},
        {QStringLiteral("D/F#"), {{2, x, 0, 2, 3, 2}, {1, 0, 0, 2, 4, 3}}},
        {QStringLiteral("D/G"), {{3, x, 0, 2, 3, 2}, {2, 0, 0, 1, 4, 3}}},
        {QStringLiteral("D7"), {{x, x, 0, 2, 1, 2}, {0, 0, 0, 2, 1, 3}}},
        {QStringLiteral("Dadd11/F#"), {{2, 0, 0, 2, 3, 3}, {1, 0, 0, 2, 3, 4}}},
        {QStringLiteral("Dm"), {{x, x, 0, 2, 3, 1}, {0, 0, 0, 2, 3, 1}}},
        {QStringLiteral("Dm7"), {{x, x, 0, 2, 1, 1}, {0, 0, 0, 2, 1, 1}}},
        {QStringLiteral("Dsus2"), {{x, x, 0, 2, 3, 0}, {0, 0, 0, 1, 3, 0}}},
        {QStringLiteral("Dsus4"), {{x, x, 0, 2, 3, 3}, {0, 0, 0, 1, 2, 3}}},
        {QStringLiteral("E"), {{0, 2, 2, 1, 0, 0}, {0, 2, 3, 1, 0, 0}}},
        {QStringLiteral("E7"), {{0, 2, 0, 1, 0, 0}, {0, 2, 0, 1, 0, 0}}},
        {QStringLiteral("Em"), {{0, 2, 2, 0, 0, 0}, {0, 2, 3, 0, 0, 0}}},
        {QStringLiteral("Em/G"), {{3, 2, 2, 0, 0, 0}, {3, 1, 2, 0, 0, 0}}},
        {QStringLiteral("Em7"), {{0, 2, 2, 0, 3, 3}, {0, 1, 2, 0, 3, 4}}},
        {QStringLiteral("Esus4"), {{0, 2, 2, 2, 0, 0}, {0, 2, 3, 4, 0, 0}}},
        {QStringLiteral("F"), {{1, 3, 3, 2, 1, 1}, {1, 3, 4, 2, 1, 1}}},
        {QStringLiteral("Fmaj7"), {{x, x, 3, 2, 1, 0}, {0, 0, 3, 2, 1, 0}}},
        {QStringLiteral("G"), {{3, 2, 0, 0, 0, 3}, {2, 1, 0, 0, 0, 3}}},
        {QStringLiteral("G6/4"), {{3, 2, 0, 0, 1, 0}, {3, 2, 0, 0, 1, 0}}},
        {QStringLiteral("G7"), {{3, 2, 0, 0, 0, 1}, {3, 2, 0, 0, 0, 1}}},
        {QStringLiteral("Gsus4"), {{3, 3, 0, 0, 1, 3}, {2, 3, 0, 0, 1, 4}}},
    };
    return shapes;
}

// Barre shapes: the E shapes have their root on the low E string (at fret f), the A shapes on
// the A string. Where a chord has both, the one lower on the neck is used.
const QList<ChordShapes::Template> &templates()
{
    constexpr int E = 4, A = 9;
    static const QList<ChordShapes::Template> shapes = {
        {QString(), E, {0, 2, 2, 1, 0, 0}, {1, 3, 4, 2, 1, 1}},
        {QString(), A, {x, 0, 2, 2, 2, 0}, {0, 1, 3, 3, 3, 1}},
        {QStringLiteral("m"), E, {0, 2, 2, 0, 0, 0}, {1, 3, 4, 1, 1, 1}},
        {QStringLiteral("m"), A, {x, 0, 2, 2, 1, 0}, {0, 1, 3, 4, 2, 1}},
        {QStringLiteral("7"), E, {0, 2, 0, 1, 0, 0}, {1, 3, 1, 2, 1, 1}},
        {QStringLiteral("7"), A, {x, 0, 2, 0, 2, 0}, {0, 1, 3, 1, 4, 1}},
        {QStringLiteral("m7"), E, {0, 2, 0, 0, 0, 0}, {1, 3, 1, 1, 1, 1}},
        {QStringLiteral("m7"), A, {x, 0, 2, 0, 1, 0}, {0, 1, 3, 1, 2, 1}},
        {QStringLiteral("maj7"), E, {0, x, 1, 1, 0, x}, {1, 0, 3, 4, 2, 0}},
        {QStringLiteral("maj7"), A, {x, 0, 2, 1, 2, 0}, {0, 1, 3, 2, 4, 1}},
        {QStringLiteral("6"), A, {x, 0, 2, 2, 2, 2}, {0, 1, 3, 3, 3, 3}},
        {QStringLiteral("sus2"), A, {x, 0, 2, 2, 0, 0}, {0, 1, 3, 4, 1, 1}},
        {QStringLiteral("sus4"), E, {0, 2, 2, 2, 0, 0}, {1, 2, 3, 4, 1, 1}},
        {QStringLiteral("sus4"), A, {x, 0, 2, 2, 3, 0}, {0, 1, 2, 3, 4, 1}},
        {QStringLiteral("7sus4"), E, {0, 2, 0, 2, 0, 0}, {1, 3, 1, 4, 1, 1}},
        {QStringLiteral("7sus4"), A, {x, 0, 2, 0, 3, 0}, {0, 1, 3, 1, 4, 1}},
        {QStringLiteral("add9"), A, {x, 0, 2, 4, 2, 0}, {0, 1, 2, 4, 3, 1}},
        {QStringLiteral("add11"), E, {0, 0, 2, 1, 0, 0}, {1, 1, 3, 2, 1, 1}},
        {QStringLiteral("dim"), A, {x, 0, 1, 2, 1, x}, {0, 1, 2, 4, 3, 0}},
        {QStringLiteral("m7b5"), A, {x, 0, 1, 0, 1, x}, {0, 1, 3, 2, 4, 0}},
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

std::optional<Shape> shape(const QString &chord, const QList<QPair<QString, QString>> &songShapes)
{
    const auto name = ChordShapes::parse(chord);
    if (!name)
        return std::nullopt;
    for (const auto &[songChord, frets] : songShapes) {
        const auto songName = ChordShapes::parse(songChord);
        if (songName && songName->root == name->root && songName->quality == name->quality
            && songName->bass == name->bass) {
            if (const auto parsed = ChordShapes::parseFrets(frets, 6))
                return parsed;
        }
    }
    return library().shape(*name);
}

}
