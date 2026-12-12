#pragma once

#include "chordshape.h"

#include <QString>

#include <optional>

namespace Ukulele {

// Shapes in standard GCEA tuning, strings in the order G, C, E, A (left to right on a chord
// diagram)
using Shape = ChordShape;

// The shape for a chord as written in the lyrics (e.g. "Am", "D/F#"), or nothing if there
// isn't one. Open shapes come from a table; other chords use movable shapes. A ukulele can't
// put a chosen note in the bass, so a slash chord uses the chord before the slash unless the
// table has its own entry.
std::optional<Shape> shape(const QString &chord);

// The table and templates, for tests
const ChordShapes::Library &library();

}
