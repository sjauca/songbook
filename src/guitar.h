#pragma once

#include "chordshape.h"

#include <QList>
#include <QPair>
#include <QString>

#include <optional>

namespace Guitar {

// Shapes in standard EADGBE tuning, strings from low E to high e
using Shape = ChordShape;

// The shape for a chord as written in the lyrics (e.g. "Am", "D/F#", "Bbm7"), or nothing if
// there isn't one. Open shapes come from a table; other chords use movable barre shapes.
// See ChordShapes::Library for the order things are tried in.
std::optional<Shape> shape(const QString &chord);

// As above, but a song's own shapes (chord name, frets from low E: "x 3 2 0 0 0") come
// first. They have no finger numbers. Pass them only for the song as written: they don't
// apply once it's transposed.
std::optional<Shape> shape(const QString &chord, const QList<QPair<QString, QString>> &songShapes);

// The table and templates, for tests
const ChordShapes::Library &library();

}
