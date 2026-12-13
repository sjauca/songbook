#include "chordshape.h"
#include "chordsheet.h"
#include "guitar.h"
#include "songjson.h"
#include "songsearch.h"
#include "ukulele.h"

#include <QDir>
#include <QSet>

#include <QFile>
#include <QTest>
#include <QVariantMap>

class TestSongbookCore : public QObject
{
    Q_OBJECT

private slots:
    void transposeChord_data();
    void transposeChord();
    void transposeChordGroup();
    void layoutSplitsWordsAndChords();
    void layoutRepeatBlocks();
    void layoutKeepsInteriorBlankLines();
    void chordsUsedIsUniqueAndTransposed();
    void progressionLine();
    void expandProgressionRows();
    void parseSongsValidatesEntries();
    void parseSongsRejectsBadDocuments();
    void parseSongsReadsAuthorAndType();
    void parseSongsReadsProgression();
    void parseSongsReadsShapes();
    void foldIgnoresCaseAccentsAndApostrophes();
    void plainLyricsStripsChordsAndBraces();
    void matchingLineFindsPlainLine();
    void guitarShapesMatchTheirChords();
    void ukuleleShapesMatchTheirChords();
    void chordNamesParse();
    void shapeLookup();
    void songShapesComeFirst();
    void diagramWindow();
    void songChordsHaveDiagrams();
    void simplifiedChord_data();
    void simplifiedChord();
    void bundledSongsAreValid();
    void chordProReadsSongs();
    void chordProSectionsAndGrids();
    void chordProRejectsWebPages();
    void gridLine();
    void annotationsAndChordRuns();
};

void TestSongbookCore::transposeChord_data()
{
    QTest::addColumn<QString>("chord");
    QTest::addColumn<int>("semitones");
    QTest::addColumn<QString>("expected");

    QTest::newRow("no shift keeps spelling") << "Bb" << 0 << "Bb";
    QTest::newRow("full octave keeps spelling") << "Bb" << 12 << "Bb";
    QTest::newRow("up") << "Am" << 2 << "Bm";
    QTest::newRow("down wraps") << "C" << -1 << "B";
    QTest::newRow("up wraps") << "B7" << 1 << "C7";
    QTest::newRow("sharp root") << "C#m" << 1 << "Dm";
    QTest::newRow("flat root") << "Bb" << 1 << "B";
    QTest::newRow("suffix kept") << "Cmaj7" << 2 << "Dmaj7";
    QTest::newRow("slash bass") << "D/F#" << -2 << "C/E";
    QTest::newRow("slash with suffix") << "Dadd11/F#" << 2 << "Eadd11/G#";
    QTest::newRow("common flat names") << "G" << 3 << "Bb";
    QTest::newRow("flat minor") << "Am" << -2 << "Gm";
    QTest::newRow("flat names everywhere") << "E" << -1 << "Eb";
    QTest::newRow("sharp names kept") << "C" << 6 << "F#";
    QTest::newRow("bass spelled as a chord tone") << "A/C#" << 2 << "B/D#";
    QTest::newRow("bass flat when that's the chord tone") << "G/B" << 3 << "Bb/D";
    QTest::newRow("bass third of a flat root") << "C/E" << 3 << "Eb/G";
    QTest::newRow("bass fifth") << "D/A" << 1 << "Eb/Bb";
    QTest::newRow("not a chord") << "N.C." << 3 << "N.C.";
    QTest::newRow("capo 2 played at capo 0") << "G" << 2 << "A";
}

void TestSongbookCore::transposeChord()
{
    QFETCH(QString, chord);
    QFETCH(int, semitones);
    QFETCH(QString, expected);
    QCOMPARE(ChordSheet::transposeChord(chord, semitones), expected);
}

void TestSongbookCore::transposeChordGroup()
{
    QCOMPARE(ChordSheet::transposeChordGroup(QStringLiteral("G | D"), 2), QStringLiteral("A | E"));
    QCOMPARE(ChordSheet::transposeChordGroup(QStringLiteral("G|D"), 0), QStringLiteral("G | D"));
    QCOMPARE(ChordSheet::transposeChordGroup(QStringLiteral(" | "), 2), QStringLiteral("/"));
    QCOMPARE(ChordSheet::transposeChordGroup(QStringLiteral("D | D G"), 2), QStringLiteral("E | E A"));
    QCOMPARE(ChordSheet::chordsUsed(QStringLiteral("s[D | D G]oar"), 0), QStringList({"D", "G"}));
}

void TestSongbookCore::layoutSplitsWordsAndChords()
{
    const QVariantList blocks = ChordSheet::layout(QStringLiteral("O Lord! [G]Make this radian[C]t,"), 0);
    QCOMPARE(blocks.size(), 1);
    const QVariantMap block = blocks[0].toMap();
    QCOMPARE(block.value("boxed").toBool(), false);

    const QVariantList lines = block.value("lines").toList();
    QCOMPARE(lines.size(), 1);
    const QVariantMap line = lines[0].toMap();
    QVERIFY(line.value("hasChords").toBool());

    const QVariantList words = line.value("words").toList();
    QCOMPARE(words.size(), 5);

    const QVariantList make = words[2].toList();
    QCOMPARE(make.size(), 1);
    QCOMPARE(make[0].toMap().value("chord").toString(), QStringLiteral("G"));
    QCOMPARE(make[0].toMap().value("text").toString(), QStringLiteral("Make"));

    const QVariantList radiant = words[4].toList();
    QCOMPARE(radiant.size(), 2);
    QCOMPARE(radiant[0].toMap().value("chord").toString(), QString());
    QCOMPARE(radiant[0].toMap().value("text").toString(), QStringLiteral("radian"));
    QCOMPARE(radiant[1].toMap().value("chord").toString(), QStringLiteral("C"));
    QCOMPARE(radiant[1].toMap().value("text").toString(), QStringLiteral("t,"));
}

void TestSongbookCore::layoutRepeatBlocks()
{
    const QVariantList blocks =
        ChordSheet::layout(QStringLiteral("Intro\n{[Am]Chorus line\nSecond}x2\nOutro"), 0);
    QCOMPARE(blocks.size(), 3);

    QCOMPARE(blocks[0].toMap().value("boxed").toBool(), false);

    const QVariantMap repeat = blocks[1].toMap();
    QCOMPARE(repeat.value("boxed").toBool(), true);
    QCOMPARE(repeat.value("label").toString(), QStringLiteral("x2"));
    QCOMPARE(repeat.value("lines").toList().size(), 2);

    const QVariantMap outro = blocks[2].toMap();
    QCOMPARE(outro.value("boxed").toBool(), false);
    QCOMPARE(outro.value("lines").toList().size(), 1);
}

void TestSongbookCore::layoutKeepsInteriorBlankLines()
{
    const QVariantList blocks = ChordSheet::layout(QStringLiteral("\nA\n\nB\n\n"), 0);
    QCOMPARE(blocks.size(), 1);
    const QVariantList lines = blocks[0].toMap().value("lines").toList();
    QCOMPARE(lines.size(), 3);
    QCOMPARE(lines[1].toMap().value("words").toList().size(), 0);
}

void TestSongbookCore::chordsUsedIsUniqueAndTransposed()
{
    const QStringList chords =
        ChordSheet::chordsUsed(QStringLiteral("[G]a [D/F#]b [G]c [Em | C]d"), 2);
    QCOMPARE(chords, QStringList({"A", "E/G#", "F#m", "D"}));
}

void TestSongbookCore::expandProgressionRows()
{
    QCOMPARE(ChordSheet::expandProgressionRows(QStringLiteral("/ G Em - C /\nI beg Thee\n\nC G /\nfor every")),
             QStringLiteral("[ | ] [G] [Em] [-] [C] [ | ]\nI beg Thee\n\n[ | ] [C] [G] [ | ]\nfor every"));
    QCOMPARE(ChordSheet::expandProgressionRows(QStringLiteral("A\nEm C\n/ and so / on /\n/ /")),
             QStringLiteral("A\nEm C\n/ and so / on /\n/ /"));
}

void TestSongbookCore::progressionLine()
{
    QCOMPARE(ChordSheet::progressionLine(QStringLiteral("C Am / G C/G")),
             QStringLiteral("[ | ] [C] [Am] [ | ] [G] [C/G] [ | ]"));
    QCOMPARE(ChordSheet::progressionLine(QStringLiteral("/ C Am / G C /")),
             QStringLiteral("[ | ] [C] [Am] [ | ] [G] [C] [ | ]"));
    QCOMPARE(ChordSheet::progressionLine(QString()), QString());
    QCOMPARE(ChordSheet::chordsUsed(ChordSheet::progressionLine(QStringLiteral("/ C Am / G C /")), 2),
             QStringList({"D", "Bm", "A"}));

    // Several lines, with a blank line kept and "-" holding a chord (it's not a chord itself)
    const QString rows = ChordSheet::progressionLine(QStringLiteral("/ G - - - /\n\nC - G -"));
    QCOMPARE(rows, QStringLiteral("[ | ] [G] [-] [-] [-] [ | ]\n\n[ | ] [C] [-] [G] [-] [ | ]"));
    QCOMPARE(ChordSheet::chordsUsed(rows, 0), QStringList({"G", "C"}));

    // A comma list is one group, transposed as a whole
    const QString list = ChordSheet::progressionLine(QStringLiteral("G, Bm,Em"));
    QCOMPARE(list, QStringLiteral("[G, Bm,Em]"));
    QCOMPARE(ChordSheet::transposeChordGroup(QStringLiteral("G, Bm,Em"), 2), QStringLiteral("A, C#m, F#m"));
    QCOMPARE(ChordSheet::chordsUsed(list, 2), QStringList({"A", "C#m", "F#m"}));

    // Labels are plain text; "//" is kept and isn't a chord
    const QString labelled = ChordSheet::progressionLine(QStringLiteral("Verse\nA - D A / E F#m D A //\nBridge\nBm7"));
    QCOMPARE(labelled, QStringLiteral("Verse\n[ | ] [A] [-] [D] [A] [ | ] [E] [F#m] [D] [A] [//]\nBridge\n[ | ] [Bm7] [ | ]"));
    QCOMPARE(ChordSheet::chordsUsed(labelled, 0), QStringList({"A", "D", "E", "F#m", "Bm7"}));
}

void TestSongbookCore::parseSongsValidatesEntries()
{
    const QByteArray json = R"([
        {"title": "Good", "origin": "Vancouver-Youth", "capo": 2, "song": "[G]Hi", "strummingpattern": "DU"},
        {"title": "No lyrics or capo", "origin": "Toronto"},
        {"title": "Variable capo", "origin": "X", "capo": -1},
        {"title": "Negative capo", "origin": "X", "capo": -2},
        {"title": "Text capo", "origin": "X", "capo": "2"},
        {"title": "", "origin": "X", "capo": 0},
        {"title": "Bad capo", "origin": "X", "capo": 12},
        {"title": "Fractional capo", "origin": "X", "capo": 1.5},
        {"title": "Missing origin", "capo": 0},
        {"title": "Null origin", "origin": null},
        {"title": "Bad origin", "origin": 5},
        {"title": "Bad lyrics", "origin": "X", "capo": 0, "song": 5},
        "not an object"
    ])";

    const SongParseResult result = parseSongs(json);
    QVERIFY(result.error.isEmpty());
    QCOMPARE(result.songs.size(), 5);
    QCOMPARE(result.skipped, 8);

    QCOMPARE(result.songs[0].title, QStringLiteral("Good"));
    QCOMPARE(result.songs[0].capo, 2);
    QCOMPARE(result.songs[0].lyrics, QStringLiteral("[G]Hi"));
    QCOMPARE(result.songs[0].strummingPattern, QStringLiteral("DU"));
    QCOMPARE(result.songs[1].capo, 0);
    QVERIFY(result.songs[1].lyrics.isEmpty());
    QCOMPARE(result.songs[2].title, QStringLiteral("Variable capo"));
    QCOMPARE(result.songs[2].capo, 0);
    QCOMPARE(result.songs[3].title, QStringLiteral("Missing origin"));
    QVERIFY(result.songs[3].origin.isEmpty());
    QCOMPARE(result.songs[4].title, QStringLiteral("Null origin"));
    QVERIFY(result.songs[4].origin.isEmpty());
}

void TestSongbookCore::parseSongsRejectsBadDocuments()
{
    QVERIFY(!parseSongs("not json").error.isEmpty());
    QVERIFY(!parseSongs(R"({"title": "x"})").error.isEmpty());
    QVERIFY(!parseSongs("[]").error.isEmpty());
    QVERIFY(!parseSongs(R"([{"title": ""}])").error.isEmpty());
}

void TestSongbookCore::parseSongsReadsAuthorAndType()
{
    const QByteArray json = R"([
        {"title": "Tagged", "origin": "X", "capo": 0, "author": "  Someone ", "type": "Prayer"},
        {"title": "Untagged", "origin": "X", "capo": 0},
        {"title": "Bad author", "origin": "X", "capo": 0, "author": 3},
        {"title": "Bad type", "origin": "X", "capo": 0, "type": ["Prayer"]}
    ])";

    const SongParseResult result = parseSongs(json);
    QVERIFY(result.error.isEmpty());
    QCOMPARE(result.songs.size(), 2);
    QCOMPARE(result.skipped, 2);
    QCOMPARE(result.songs[0].author, QStringLiteral("Someone"));
    QCOMPARE(result.songs[0].type, QStringLiteral("Prayer"));
    QVERIFY(result.songs[1].author.isEmpty());
    QVERIFY(result.songs[1].type.isEmpty());
}

void TestSongbookCore::parseSongsReadsProgression()
{
    const QByteArray json = R"([
        {"title": "With", "progression": "  C  Am / G C \n\n  G   D "},
        {"title": "Without", "song": "/ G D /\nla"},
        {"title": "Bad progression", "progression": ["C"]}
    ])";

    const SongParseResult result = parseSongs(json);
    QCOMPARE(result.songs.size(), 2);
    QCOMPARE(result.skipped, 1);
    QCOMPARE(result.songs[0].progression, QStringLiteral("C Am / G C\n\nG D"));
    QVERIFY(result.songs[1].progression.isEmpty());
    QCOMPARE(result.songs[1].lyrics, QStringLiteral("[ | ] [G] [D] [ | ]\nla"));
}

void TestSongbookCore::parseSongsReadsShapes()
{
    const QByteArray json = R"([
        {"title": "With", "shapes": {"Cmaj7": "x 3 2 0 0 0", "Fmaj7sus2": " x x 3 0 1  0/3 "}},
        {"title": "Five strings", "shapes": {"C": "x 3 2 0 1"}},
        {"title": "Bad fret", "shapes": {"C": "x 3 2 0 1 y"}},
        {"title": "Not an object", "shapes": "x 3 2 0 0 0"}
    ])";

    const SongParseResult result = parseSongs(json);
    QCOMPARE(result.songs.size(), 1);
    QCOMPARE(result.skipped, 3);
    const QList<QPair<QString, QString>> expected = {{"Cmaj7", "x 3 2 0 0 0"}, {"Fmaj7sus2", "x x 3 0 1 0/3"}};
    QCOMPARE(result.songs[0].shapes, expected);
}

void TestSongbookCore::foldIgnoresCaseAccentsAndApostrophes()
{
    QCOMPARE(SongSearch::fold(QStringLiteral("Bah\u00E1\u2019u\u2019ll\u00E1h")), QStringLiteral("bahaullah"));
    QCOMPARE(SongSearch::fold(QStringLiteral("  O  Lord!\nMake ")), QStringLiteral("o lord! make"));
}

void TestSongbookCore::plainLyricsStripsChordsAndBraces()
{
    QCOMPARE(SongSearch::plainLyrics(QStringLiteral("radian[C]t\n{[G]Sing it}x2")), QStringLiteral("radiant\nSing itx2"));
}

void TestSongbookCore::matchingLineFindsPlainLine()
{
    const QString lyrics = QStringLiteral("O Lord! [G]Make this youth radian[C]t,\nAnd confer Thy [D]bounty");
    QCOMPARE(SongSearch::matchingLine(lyrics, QStringLiteral("RADIANT")), QStringLiteral("O Lord! Make this youth radiant,"));
    QCOMPARE(SongSearch::matchingLine(lyrics, QStringLiteral("bounty")), QStringLiteral("And confer Thy bounty"));
    QVERIFY(SongSearch::matchingLine(lyrics, QStringLiteral("radiant, and confer")).isEmpty());
    QVERIFY(SongSearch::matchingLine(lyrics, QStringLiteral("   ")).isEmpty());
}

namespace {

const QList<int> kGuitarTuning = {4, 9, 2, 7, 11, 4}; // E A D G B E
const QList<int> kUkuleleTuning = {7, 0, 4, 9};        // G C E A

// The notes in each chord quality the shape tables use, as semitones above the root
const QHash<QString, QList<int>> &qualityIntervals()
{
    static const QHash<QString, QList<int>> intervals = {
        {"", {0, 4, 7}}, {"m", {0, 3, 7}}, {"7", {0, 4, 7, 10}}, {"m7", {0, 3, 7, 10}},
        {"maj7", {0, 4, 7, 11}}, {"6", {0, 4, 7, 9}}, {"sus2", {0, 2, 7}}, {"sus4", {0, 5, 7}},
        {"7sus4", {0, 5, 7, 10}}, {"add9", {0, 4, 7, 2}}, {"add11", {0, 4, 7, 5}},
        {"dim", {0, 3, 6}}, {"m7b5", {0, 3, 6, 10}}, {"maj7sus2", {0, 2, 7, 11}},
        {"mb6b9", {0, 3, 7, 8, 1}},
    };
    return intervals;
}

// What's wrong with a shape for a chord, or an empty string. It must sound exactly the chord's
// notes, except that the fifth may be left out and a slash chord's bass note is allowed. With
// bassFirst (guitar), the lowest string played must be the bass note: the slash note, or else
// the root. The fingering must be playable: fingers 1–4 on fretted strings only, within five
// frets.
QString shapeProblem(const ChordShape &shape, const ChordShapes::ChordName &name, const QList<int> &tuning, bool bassFirst)
{
    if (shape.frets.size() != tuning.size())
        return QStringLiteral("wrong number of strings");
    if (!shape.fingers.isEmpty() && shape.fingers.size() != tuning.size())
        return QStringLiteral("wrong number of fingers");
    if (!qualityIntervals().contains(name.quality))
        return QStringLiteral("unknown quality ") + name.quality;

    QSet<int> wanted;
    for (int interval : qualityIntervals()[name.quality])
        wanted.insert((name.root + interval) % 12);
    QSet<int> sounded;
    int lowest = -1;
    int low = 99, high = 0;
    for (int i = 0; i < tuning.size(); ++i) {
        const int fret = shape.frets[i];
        if (fret < 0)
            continue;
        const int pitch = (tuning[i] + fret) % 12;
        sounded.insert(pitch);
        if (lowest < 0)
            lowest = pitch;
        if (fret > 0) {
            low = std::min(low, fret);
            high = std::max(high, fret);
            if (!shape.fingers.isEmpty() && (shape.fingers[i] < 1 || shape.fingers[i] > 4))
                return QStringLiteral("fretted string without a finger");
        } else if (!shape.fingers.isEmpty() && shape.fingers[i] != 0) {
            return QStringLiteral("finger on an open or muted string");
        }
    }
    if (high > 0 && high - low > 4)
        return QStringLiteral("stretch wider than five frets");

    QSet<int> missing = wanted - sounded;
    missing.remove((name.root + 7) % 12);
    if (!missing.isEmpty())
        return QStringLiteral("missing a note");
    QSet<int> extra = sounded - wanted;
    if (name.bass >= 0)
        extra.remove(name.bass);
    if (!extra.isEmpty())
        return QStringLiteral("has a note outside the chord");
    if (bassFirst && lowest != (name.bass >= 0 ? name.bass : name.root))
        return QStringLiteral("lowest note isn't the bass");
    return {};
}

// Checks every table entry (except those in skip, whose quality isn't a plain chord) and every
// template at every root
void checkLibrary(const ChordShapes::Library &library, const QList<int> &tuning, bool bassFirst, const QStringList &skip)
{
    for (const QString &chord : library.tableChords()) {
        if (skip.contains(chord))
            continue;
        const auto name = ChordShapes::parse(chord);
        QVERIFY2(name, qPrintable(chord));
        const auto shape = library.shape(chord);
        QVERIFY2(shape, qPrintable(chord));
        const QString problem = shapeProblem(*shape, *name, tuning, bassFirst);
        QVERIFY2(problem.isEmpty(), qPrintable(chord + ": " + problem));
    }
    for (const ChordShapes::Template &shape : library.templates()) {
        QVERIFY(shape.offsets.contains(0));
        for (int fret = 0; fret <= 12; ++fret) {
            const ChordShapes::ChordName name{(shape.rootAtZero + fret) % 12, shape.quality, -1};
            const QString problem = shapeProblem(ChordShapes::place(shape, fret), name, tuning, bassFirst);
            QVERIFY2(problem.isEmpty(), qPrintable(QStringLiteral("template %1 (root %2) at fret %3: %4")
                                                     .arg(shape.quality).arg(shape.rootAtZero).arg(fret).arg(problem)));
        }
    }
}

}

// G6/4 is kept as the bundled image drew it: a voicing with five different notes, not a plain
// chord
void TestSongbookCore::guitarShapesMatchTheirChords()
{
    checkLibrary(Guitar::library(), kGuitarTuning, true, {QStringLiteral("G6/4")});
}

// A ukulele's G string is tuned high, so the lowest string isn't the bass and isn't checked.
// The chords that had bundled guitar images must all have a ukulele shape (G6/4 has none: its
// voicing doesn't reduce to four strings distinguishable from Cmaj7).
void TestSongbookCore::ukuleleShapesMatchTheirChords()
{
    checkLibrary(Ukulele::library(), kUkuleleTuning, false, {});
    static const QStringList formerImages = {
        "A", "A7", "Am", "Am7", "Asus2", "B", "B7", "Bm", "C", "C/G", "C#m", "Cmaj7", "D", "D/F#",
        "D/G", "Dadd11/F#", "Dm", "Dm7", "E", "Em", "Em/G", "Em7", "F", "Fmaj7", "G", "G7",
    };
    for (const QString &chord : formerImages)
        QVERIFY2(Ukulele::shape(chord), qPrintable(chord));
}

void TestSongbookCore::chordNamesParse()
{
    const auto check = [](const QString &chord, int root, const QString &quality, int bass) {
        const auto name = ChordShapes::parse(chord);
        QVERIFY2(name, qPrintable(chord));
        QCOMPARE(name->root, root);
        QCOMPARE(name->quality, quality);
        QCOMPARE(name->bass, bass);
    };
    check("Bbm7/F", 10, "m7", 5);
    check("A#m", 10, "m", -1);
    check("Cmin7", 0, "m7", -1);
    check("CM7", 0, "maj7", -1);
    check("Cmaj", 0, "", -1);
    check("Dsus", 2, "sus4", -1);
    check("G(2nd time)", 7, "", -1);
    check("C(add9)", 0, "add9", -1);
    check("G6/4", 7, "6/4", -1);
    check("C/C", 0, "", -1);
    QVERIFY(!ChordShapes::parse("N.C."));
    QVERIFY(!ChordShapes::parse(""));
}

void TestSongbookCore::shapeLookup()
{
    // Sharps and flats find the same shape
    QCOMPARE(Guitar::shape("A#m")->frets, Guitar::shape("Bbm")->frets);
    QCOMPARE(Ukulele::shape("Gb7")->frets, Ukulele::shape("F#7")->frets);
    // A slash chord with its own entry uses it; otherwise the chord before the slash
    QCOMPARE(Guitar::shape("D/F#")->frets, QList<int>({2, -1, 0, 2, 3, 2}));
    QCOMPARE(Guitar::shape("E/G#")->frets, Guitar::shape("E")->frets);
    QCOMPARE(Ukulele::shape("Bb/D")->frets, Ukulele::shape("Bb")->frets);
    // Open chords from the table, others from the lowest template
    QCOMPARE(Guitar::shape("C")->frets, QList<int>({-1, 3, 2, 0, 1, 0}));
    QCOMPARE(Guitar::shape("Bb")->frets, QList<int>({-1, 1, 3, 3, 3, 1}));
    QCOMPARE(Guitar::shape("F#m")->frets, QList<int>({2, 4, 4, 2, 2, 2}));
    QCOMPARE(Guitar::shape("C#m")->frets, QList<int>({-1, 4, 6, 6, 5, 4}));
    QCOMPARE(Ukulele::shape("Bb")->frets, QList<int>({3, 2, 1, 1}));
    QVERIFY(!Guitar::shape("Fmaj7sus2"));
    QVERIFY(!Guitar::shape("N.C."));
}

void TestSongbookCore::songShapesComeFirst()
{
    const QList<QPair<QString, QString>> shapes = {{"Cmaj7", "x 3 2 0 0 0/3"}, {"Fsus2", "1 3 3 0 1 1"}};
    const auto cmaj7 = Guitar::shape("Cmaj7", shapes);
    QCOMPARE(cmaj7->frets, QList<int>({-1, 3, 2, 0, 0, 0}));
    QVERIFY(cmaj7->fingers.isEmpty());
    QCOMPARE(Guitar::shape("Fsus2", shapes)->frets, QList<int>({1, 3, 3, 0, 1, 1}));
    // Not in the song's shapes: the usual lookup
    QCOMPARE(Guitar::shape("C", shapes)->frets, Guitar::shape("C")->frets);
    // A song shape that can't be read is skipped
    QCOMPARE(Guitar::shape("Am", {{"Am", "x 0 2 2 1"}})->frets, Guitar::shape("Am")->frets);
    QVERIFY(!ChordShapes::parseFrets("x 0 2 2 1 q", 6));
}

void TestSongbookCore::diagramWindow()
{
    const auto window = [](const QString &chord) { return ChordShapes::window(*Guitar::shape(chord)); };
    QCOMPARE(window("C").baseFret, 1);
    QCOMPARE(window("C").fretCount, 4);
    QCOMPARE(window("F#m").baseFret, 1); // fret 2 to 4 still fits from the nut
    QCOMPARE(window("C#m").baseFret, 4);
    QCOMPARE(window("C#m").fretCount, 4);
    QCOMPARE(window("Badd9").baseFret, 2); // x 2 4 6 4 2 needs five frets
    QCOMPARE(window("Badd9").fretCount, 5);
}

// Every chord in the bundled songs, at every transposition, has a diagram for both
// instruments, apart from known gaps: unusual chords that only the song's own shapes cover,
// at the written key
void TestSongbookCore::songChordsHaveDiagrams()
{
    QFile file(QStringLiteral(SONGBOOK_SOURCE_DIR "/resources/data/songs.cho"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const SongParseResult result = parseSongs(file.readAll());
    QVERIFY(!result.songs.isEmpty());

    static const QStringList acceptedGaps = {"mb6b9", "maj7sus2"};
    QSet<QString> missing;
    for (const Song &song : result.songs) {
        const QString source = ChordSheet::progressionLine(song.progression) + u'\n' + song.lyrics;
        for (int semitones = -11; semitones <= 11; ++semitones) {
            const auto songShapes = semitones == 0 ? song.shapes : QList<QPair<QString, QString>>();
            for (const QString &chord : ChordSheet::chordsUsed(source, semitones)) {
                const auto name = ChordShapes::parse(chord);
                if (name && acceptedGaps.contains(name->quality))
                    continue;
                if (!Guitar::shape(chord, songShapes))
                    missing.insert(QStringLiteral("guitar ") + chord);
                if (!Ukulele::shape(chord))
                    missing.insert(QStringLiteral("ukulele ") + chord);
            }
        }
    }
    QStringList list(missing.cbegin(), missing.cend());
    list.sort();
    QVERIFY2(list.isEmpty(), qPrintable(list.join(", ")));
}

void TestSongbookCore::simplifiedChord_data()
{
    QTest::addColumn<QString>("chord");
    QTest::addColumn<QString>("expected");

    QTest::newRow("major") << "C" << "C";
    QTest::newRow("sharp") << "C#" << "C#";
    QTest::newRow("minor") << "Cm" << "Cm";
    QTest::newRow("sharp minor") << "C#m" << "C#m";
    QTest::newRow("flat minor") << "Bbm" << "Bbm";
    QTest::newRow("maj7 is major") << "C#maj7" << "C#";
    QTest::newRow("m7 is minor") << "C#m7" << "C#m";
    QTest::newRow("min spelling") << "Cmin7" << "Cm";
    QTest::newRow("altered extension") << "C#b9" << "C#";
    QTest::newRow("seventh") << "G7" << "G";
    QTest::newRow("sus") << "Asus2" << "A";
    QTest::newRow("dim") << "Bdim" << "B";
    QTest::newRow("slash") << "C/G" << "C";
    QTest::newRow("slash with quality") << "Dadd11/F#" << "D";
    QTest::newRow("minor slash") << "Em/G" << "Em";
    QTest::newRow("note in brackets") << "G(2nd time)" << "G";
    QTest::newRow("not a chord") << "N.C." << "N.C.";
}

void TestSongbookCore::simplifiedChord()
{
    QFETCH(QString, chord);
    QFETCH(QString, expected);
    QCOMPARE(ChordSheet::simplifiedChord(chord), expected);
}

void TestSongbookCore::bundledSongsAreValid()
{
    QFile file(QStringLiteral(SONGBOOK_SOURCE_DIR "/resources/data/songs.cho"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const SongParseResult result = parseSongs(file.readAll());
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.skipped, 0);
}

void TestSongbookCore::chordProReadsSongs()
{
    const QByteArray text = R"(# A comment line
{title: First}
{artist: The Báb}
{meta: type Prayer}
{meta: origin Haifa}
{capo: 3}
{meta: strumming D-DU}
{key: G}
{define: Cmaj7 base-fret 1 frets x 3 2 0 0 0}
{define: Bm base-fret 2 frets x 1 3 3 2 1}

[G]Hello [C]there

{new_song}
{t: Second}
{lyricist: ‘Abdu’l-Bahá}
{artist: Someone else}
Words

{new_song}
No title here

{new_song}
{title: Third}
{title: Fourth}
More words
)";

    const SongParseResult result = parseSongs(text);
    QVERIFY(result.error.isEmpty());
    QCOMPARE(result.skipped, 1);
    QCOMPARE(result.songs.size(), 3);
    const Song &first = result.songs[0];
    QCOMPARE(first.title, QStringLiteral("First"));
    QCOMPARE(first.author, QStringLiteral("The Báb"));
    QCOMPARE(first.type, QStringLiteral("Prayer"));
    QCOMPARE(first.origin, QStringLiteral("Haifa"));
    QCOMPARE(first.capo, 3);
    QCOMPARE(first.strummingPattern, QStringLiteral("D-DU"));
    QCOMPARE(first.lyrics, QStringLiteral("[G]Hello [C]there"));
    QCOMPARE(first.shapes.size(), 2);
    QCOMPARE(first.shapes[1], qMakePair(QStringLiteral("Bm"), QStringLiteral("x 2 4 4 3 2")));
    QCOMPARE(result.songs[1].author, QStringLiteral("‘Abdu’l-Bahá"));
    QCOMPARE(result.songs[1].lyrics, QStringLiteral("Words"));
    QCOMPARE(result.songs[2].title, QStringLiteral("Fourth"));
}

void TestSongbookCore::chordProSectionsAndGrids()
{
    const QByteArray text = R"({title: Sections}
{comment: A note}
{start_of_grid label="Intro"}
| C . Am . | G . C . ||
{end_of_grid}

{start_of_verse label="x2"}
[Em][*|][C]Line one
Line two
{end_of_verse}
{start_of_chorus}
Chorus line
{end_of_chorus}
{start_of_verse: Verse 2}
Plain {braces}
{end_of_verse}
{chorus}
)";

    const SongParseResult result = parseSongs(text);
    QCOMPARE(result.songs.size(), 1);
    QCOMPARE(result.songs[0].lyrics, QStringLiteral(
        "A note\n[*Intro]\n[ | ] [C] [-] [Am] [-] [ | ] [G] [-] [C] [-] [//]\n\n"
        "{[Em | C]Line one\nLine two}x2\n{Chorus line}Chorus\nVerse 2\nPlain (braces)\n{Chorus line}Chorus"));
}

void TestSongbookCore::chordProRejectsWebPages()
{
    const SongParseResult result = parseSongs("<!DOCTYPE html><html><body>Sign in</body></html>");
    QVERIFY(result.songs.isEmpty());
    QVERIFY(result.error.contains(QStringLiteral("web page")));
}

void TestSongbookCore::gridLine()
{
    QCOMPARE(ChordSheet::gridLine(QStringLiteral("| G . . . | C . G . |")),
             QStringLiteral("[ | ] [G] [-] [-] [-] [ | ] [C] [-] [G] [-] [ | ]"));
    QCOMPARE(ChordSheet::gridLine(QStringLiteral("Verse |: A~E . | D . :| x2")),
             QStringLiteral("[*Verse]\n[//] [A] [E] [-] [ | ] [D] [-] [//]\nx2"));
    QCOMPARE(ChordSheet::gridLine(QStringLiteral("   ")), QString());
}

void TestSongbookCore::annotationsAndChordRuns()
{
    QCOMPARE(ChordSheet::transposeChordGroup(QStringLiteral("*Coda"), 2), QStringLiteral("Coda"));
    QCOMPARE(ChordSheet::transposeChordGroup(QStringLiteral("A B"), 2), QStringLiteral("B C#"));
    QCOMPARE(ChordSheet::chordsUsed(QStringLiteral("[*Verse A] [G]x"), 0), QStringList({"G"}));
    const QVariantList blocks = ChordSheet::layout(QStringLiteral("[*Intro] [C]\n[G]words"), 0);
    const QVariantList lines = blocks[0].toMap().value("lines").toList();
    QVERIFY(lines[0].toMap().value("chordOnly").toBool());
    QVERIFY(!lines[1].toMap().value("chordOnly").toBool());
}

QTEST_APPLESS_MAIN(TestSongbookCore)

#include "tst_songbookcore.moc"
