#pragma once

#include <QHash>
#include <QList>
#include <QString>

#include <optional>

// A fingering for a fretted instrument. Both lists have one entry per string, in the order the
// strings appear left to right on a chord diagram (lowest string first).
struct ChordShape
{
    QList<int> frets;   // absolute, counted from the nut: 0 = open string, -1 = not played
    QList<int> fingers; // 0 = no finger; 1 index to 4 little. The same finger on the same fret
                        // across several strings is a barre. Empty when the fingering isn't
                        // known (a song's own shapes): the diagram then shows plain dots.
};

// The part of the neck a diagram shows: baseFret is the fret at the top of the grid (1 = from
// the nut, which is then drawn thick), fretCount how many frets the grid has (at least 4)
struct DiagramWindow
{
    int baseFret = 1;
    int fretCount = 4;
};

namespace ChordShapes {

// A chord name split into pitch classes (0 = C … 11 = B) and a normalised quality:
// "Bbm7/F" is {10, "m7", 5}. bass is -1 when there's no slash note.
struct ChordName
{
    int root = 0;
    QString quality;
    int bass = -1;
};

// Synonyms are folded together ("min7" is "m7", "M7" is "maj7", "sus" is "sus4"), and text in
// brackets is dropped unless it's a chord extension ("G(2nd time)" is G, "C(add9)" is Cadd9).
// Nothing for text that doesn't start with a note name.
std::optional<ChordName> parse(const QString &chord);

// A movable shape: the frets are offsets from a starting fret f (at least one string has offset
// 0, -1 = not played), and rootAtZero is the chord's root at f = 0. At f the root is
// rootAtZero + f. fingers are for the shape played at f ≥ 1, where the offset-0 strings are
// barred or fingered by finger 1 (see place() for f = 0).
struct Template
{
    QString quality;
    int rootAtZero;
    QList<int> offsets;
    QList<int> fingers;
};

// Looks up a chord in a table of fixed shapes (keyed by chord name, any spelling) and then in
// movable templates:
// 1. the table entry for the exact chord, slash note included;
// 2. for a slash chord without one, the chord before the slash (the shape doesn't play the
//    slash note in the bass);
// 3. the table entry for the chord, then the template placed lowest on the neck (from fret 0,
//    as an open chord).
class Library
{
public:
    Library(const QHash<QString, ChordShape> &table, const QList<Template> &templates);

    std::optional<ChordShape> shape(const QString &chord) const;
    std::optional<ChordShape> shape(const ChordName &chord) const;

    // The chords in the table as written, and the templates, for tests
    QStringList tableChords() const;
    const QList<Template> &templates() const { return m_templates; }

private:
    std::optional<ChordShape> plainShape(int root, const QString &quality) const;

    QHash<QString, ChordShape> m_table; // keyed by key()
    QStringList m_tableChords;
    QList<Template> m_templates;
};

// Places a template at fret f (0–11). At 0 it's an open chord.
ChordShape place(const Template &shape, int fret);

// "x 3 2 0 0 0" (a song's own shapes: x not played, "0/3" either fret, the first is used) as a
// shape without fingers. Nothing if a value isn't a fret or the count isn't strings.
std::optional<ChordShape> parseFrets(const QString &frets, int strings);

// The window a diagram needs: from the nut when every fretted note is within the first four
// frets, otherwise starting at the lowest fretted note, tall enough for the highest
DiagramWindow window(const ChordShape &shape);

}
