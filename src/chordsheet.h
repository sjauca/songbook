#pragma once

#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace ChordSheet {

QString transposeChord(const QString &chord, int semitones);
QString transposeChordGroup(const QString &group, int semitones);

// Returns a list of blocks:
//   { boxed: bool, label: string, lines: [ { hasChords: bool, words: [ [ { chord, text } ] ] } ] }
QVariantList layout(const QString &lyrics, int semitones);

QStringList chordsUsed(const QString &lyrics, int semitones);

// The song's chord progression as chord-only lyric lines. Each line is either bars ("C Am / G C",
// shown with a bar at each end; "-" holds the chord a beat; "//" is kept as written), a comma list
// of the chords used ("G, Bm, Em"), shown as one group, or a label such as "Chorus", shown as
// plain text. Blank lines are kept.
QString progressionLine(const QString &progression);

// Lyrics with each line written as bars ("/ G Em C /": chords, "-" holds and "//" only, with at
// least one bar) turned into a chord-only line, as progressionLine does. Used for songs whose
// sections each have their own progression.
QString expandProgressionRows(const QString &lyrics);

// One line of a ChordPro grid ("| C . Am . | G . C . ||") as a chord-only lyric line, drawn like a
// progression row: "." (and "/") show as "-", "|" as "/", and other bar symbols (||, |., :|…) as
// "//". Text before the first bar becomes an annotation line above it, text after the last bar a
// line below it.
QString gridLine(const QString &line);

// A chord reduced to its root and, if it's minor, an "m": at most 3 characters, like a key name.
// "C#maj7" -> "C#", "C#m7" -> "C#m", "Dadd11/F#" -> "D", "Bbm" -> "Bbm". Anything that doesn't
// start with a note (like "N.C.") is returned unchanged.
QString simplifiedChord(const QString &chord);

}
