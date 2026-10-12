#include "chordsheet.h"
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
    void diagramFileName();
    void parseSongsValidatesEntries();
    void parseSongsRejectsBadDocuments();
    void parseSongsReadsAuthorAndType();
    void parseSongsReadsProgression();
    void parseSongsReadsShapes();
    void shapeTable();
    void foldIgnoresCaseAccentsAndApostrophes();
    void plainLyricsStripsChordsAndBraces();
    void matchingLineFindsPlainLine();
    void ukuleleShapesMatchTheirChords();
    void simplifiedChord_data();
    void simplifiedChord();
    void bundledSongsAreValid();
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

void TestSongbookCore::diagramFileName()
{
    QCOMPARE(ChordSheet::diagramFileName(QStringLiteral("D/F#")), QStringLiteral("D-F#.png"));
    QCOMPARE(ChordSheet::diagramFileName(QStringLiteral("Am")), QStringLiteral("Am.png"));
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
        {"title": "Without"},
        {"title": "Bad progression", "progression": ["C"]}
    ])";

    const SongParseResult result = parseSongs(json);
    QCOMPARE(result.songs.size(), 2);
    QCOMPARE(result.skipped, 1);
    QCOMPARE(result.songs[0].progression, QStringLiteral("C Am / G C\n\nG D"));
    QVERIFY(result.songs[1].progression.isEmpty());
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

void TestSongbookCore::shapeTable()
{
    // In playing order; high e at the top; each column centred under its chord name
    const QString table = ChordSheet::shapeTable({{"Fsus2", "1 3 3 0 1 1"}, {"Cmaj7", "x 3 2 0 0 0"}},
                                                 {"C", "Cmaj7", "Fsus2"});
    QCOMPARE(table, QStringLiteral("    Cmaj7   Fsus2\n"
                                   "e     0       1\n"
                                   "B     0       1\n"
                                   "G     0       0\n"
                                   "D     2       3\n"
                                   "A     3       3\n"
                                   "E     x       1"));
    QVERIFY(ChordSheet::shapeTable({}, {}).isEmpty());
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

// Every chord with a bundled guitar diagram should have a ukulele shape (G6/4 is the known
// exception), and each shape's strings should sound exactly the chord's notes, optionally
// leaving out the fifth, as four-string voicings often do.
void TestSongbookCore::ukuleleShapesMatchTheirChords()
{
    static const QStringList noteNames = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static const QHash<QString, QList<int>> qualities = {
        {"", {0, 4, 7}}, {"m", {0, 3, 7}}, {"7", {0, 4, 7, 10}}, {"m7", {0, 3, 7, 10}},
        {"maj7", {0, 4, 7, 11}}, {"sus2", {0, 2, 7}}, {"add11", {0, 4, 7, 5}},
    };
    static const QList<int> tuning = {7, 0, 4, 9}; // G C E A

    const QStringList files = QDir(QStringLiteral(SONGBOOK_SOURCE_DIR "/resources/chords")).entryList({"*.png"});
    QVERIFY(!files.isEmpty());
    for (QString chord : files) {
        chord.chop(4);
        chord.replace(u'-', u'/');
        if (chord == QStringLiteral("G6/4"))
            continue;

        const auto shape = Ukulele::shape(chord);
        QVERIFY2(shape, qPrintable(chord));
        QCOMPARE(shape->frets.size(), 4);
        QCOMPARE(shape->fingers.size(), 4);

        QString name = chord == QStringLiteral("EmG") ? QStringLiteral("Em") : chord.section(u'/', 0, 0);
        const int rootLength = name.size() > 1 && name[1] == u'#' ? 2 : 1;
        const int root = noteNames.indexOf(name.left(rootLength));
        QVERIFY2(root >= 0 && qualities.contains(name.mid(rootLength)), qPrintable(chord));

        QSet<int> wanted;
        for (int interval : qualities[name.mid(rootLength)])
            wanted.insert((root + interval) % 12);
        QSet<int> sounded;
        for (int i = 0; i < 4; ++i)
            sounded.insert((tuning[i] + shape->frets[i]) % 12);

        QSet<int> missing = wanted - sounded;
        missing.remove((root + 7) % 12);
        QVERIFY2(missing.isEmpty(), qPrintable(chord + " is missing a note"));
        // A slash chord's bass may also be sounded, e.g. the G in D/G
        QSet<int> extra = sounded - wanted;
        if (chord.contains(u'/'))
            extra.remove(noteNames.indexOf(chord.section(u'/', 1)));
        QVERIFY2(extra.isEmpty(), qPrintable(chord + " has a note outside the chord"));
    }

    QVERIFY(!Ukulele::shape(QStringLiteral("Bb")));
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
    QFile file(QStringLiteral(SONGBOOK_SOURCE_DIR "/resources/data/songs.json"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const SongParseResult result = parseSongs(file.readAll());
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.skipped, 0);
}

QTEST_APPLESS_MAIN(TestSongbookCore)

#include "tst_songbookcore.moc"
