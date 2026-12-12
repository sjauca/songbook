#pragma once

#include "songjson.h"

#include <QByteArray>

// Reads a ChordPro song library: songs separated by {new_song}, each with a {title}. Supports the
// subset this app's songs use: {title}, {artist}/{lyricist} (the author), {capo}, {meta: type …},
// {meta: origin …}, {meta: strumming …}, {define} (as shapes), {comment}, sections (a chorus, or
// a section labelled like "x2", becomes a repeat box), {chorus}, and grids (as progression rows).
// Other directives and # comment lines are ignored. Songs are returned in the app's own lyric
// markup, so the rest of the app reads them as before.
SongParseResult parseChordPro(const QByteArray &text);
