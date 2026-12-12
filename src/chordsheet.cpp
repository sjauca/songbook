#include "chordsheet.h"

#include <QRegularExpression>
#include <QVariantMap>

#include <algorithm>
#include <array>

namespace {

const std::array<QLatin1StringView, 12> kKeys = {
    QLatin1StringView("C"), QLatin1StringView("C#"), QLatin1StringView("D"), QLatin1StringView("Eb"),
    QLatin1StringView("E"), QLatin1StringView("F"), QLatin1StringView("F#"), QLatin1StringView("G"),
    QLatin1StringView("Ab"), QLatin1StringView("A"), QLatin1StringView("Bb"), QLatin1StringView("B"),
};

int noteLength(const QString &s, qsizetype pos)
{
    if (pos >= s.size() || s[pos] < u'A' || s[pos] > u'G')
        return 0;
    if (pos + 1 < s.size() && (s[pos + 1] == u'#' || s[pos + 1] == u'b'))
        return 2;
    return 1;
}

int shiftedIndex(QStringView note, int semitones)
{
    static constexpr std::array<int, 7> base = {9, 11, 0, 2, 4, 5, 7};
    int index = base[note[0].unicode() - 'A'];
    if (note.size() > 1)
        index += note[1] == u'#' ? 1 : -1;
    return ((index + semitones) % 12 + 12) % 12;
}

QString shiftNote(QStringView note, int semitones)
{
    return kKeys[shiftedIndex(note, semitones)];
}

// A slash chord's bass is spelled as a note of the chord (E/G#, not E/Ab; Bb/D), by taking the
// sharp or flat name whose letter is an even number of letters above the root's
QString shiftBass(QStringView bass, QStringView root, int semitones)
{
    const int index = shiftedIndex(bass, semitones);
    if (kKeys[index].size() == 1)
        return kKeys[index];
    const QString sharp = kKeys[index - 1] + u'#';
    const QString flat = kKeys[(index + 1) % 12] + u'b';
    static const QString letters = QStringLiteral("CDEFGAB");
    const int distance = (letters.indexOf(sharp[0]) - letters.indexOf(root[0]) + 7) % 7;
    return distance % 2 == 0 ? sharp : flat;
}

bool isBar(const QString &token)
{
    return token == u'/' || token == QLatin1String("//");
}

bool isProgressionToken(const QString &token)
{
    static const QRegularExpression chordName(QStringLiteral(
        "^[A-G][#b]?(m|M|maj|min|dim|aug|sus|add)?\\d*((sus|add|maj|b|#)\\d+)*(\\([^)]*\\))?(/[A-G][#b]?)?$"));
    return isBar(token) || token == u'-' || chordName.match(token).hasMatch();
}

QString barRow(QStringList tokens)
{
    if (!isBar(tokens.first()))
        tokens.prepend(QStringLiteral("/"));
    if (!isBar(tokens.last()))
        tokens.append(QStringLiteral("/"));
    QStringList markers;
    for (const QString &token : tokens)
        markers.append(token == u'/' ? QStringLiteral("[ | ]") : u'[' + token + u']');
    return markers.join(u' ');
}

struct Piece
{
    QString chord;
    QString text;
};

QList<Piece> splitPieces(const QString &line, int semitones)
{
    QList<Piece> pieces;
    QString text;
    QString chord;
    qsizetype pos = 0;
    while (pos < line.size()) {
        const qsizetype open = line.indexOf(u'[', pos);
        const qsizetype close = open < 0 ? -1 : line.indexOf(u']', open + 1);
        if (open < 0 || close < 0) {
            text += line.mid(pos);
            break;
        }
        text += line.mid(pos, open - pos);
        if (!chord.isEmpty() || !text.isEmpty())
            pieces.append({chord, text});
        chord = ChordSheet::transposeChordGroup(line.mid(open + 1, close - open - 1), semitones);
        text.clear();
        pos = close + 1;
    }
    if (!chord.isEmpty() || !text.isEmpty())
        pieces.append({chord, text});
    return pieces;
}

QVariantMap pieceMap(const QString &chord, const QString &text)
{
    return {{QStringLiteral("chord"), chord}, {QStringLiteral("text"), text}};
}

QVariantMap layoutLine(const QString &line, int semitones)
{
    QVariantList words;
    QVariantList word;
    bool hasChords = false;
    bool hasText = false;

    for (const Piece &piece : splitPieces(line, semitones)) {
        hasChords = hasChords || !piece.chord.isEmpty();
        hasText = hasText || !piece.text.trimmed().isEmpty();
        const QStringList segments = piece.text.split(u' ');
        for (qsizetype i = 0; i < segments.size(); ++i) {
            if (i > 0 && !word.isEmpty()) {
                words.append(QVariant(word));
                word.clear();
            }
            const QString chord = i == 0 ? piece.chord : QString();
            if (!segments[i].isEmpty() || !chord.isEmpty())
                word.append(pieceMap(chord, segments[i]));
        }
    }
    if (!word.isEmpty())
        words.append(QVariant(word));

    return {{QStringLiteral("hasChords"), hasChords},
            {QStringLiteral("chordOnly"), hasChords && !hasText},
            {QStringLiteral("words"), words}};
}

QVariantMap layoutBlock(const QString &text, bool boxed, const QString &label, int semitones)
{
    QStringList lines = text.split(u'\n');
    while (!lines.isEmpty() && lines.first().trimmed().isEmpty())
        lines.removeFirst();
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
        lines.removeLast();

    QVariantList lineMaps;
    for (const QString &line : lines)
        lineMaps.append(layoutLine(line, semitones));

    return {{QStringLiteral("boxed"), boxed},
            {QStringLiteral("label"), label},
            {QStringLiteral("lines"), lineMaps}};
}

}

namespace ChordSheet {

QString transposeChord(const QString &chord, int semitones)
{
    if (semitones % 12 == 0)
        return chord;

    const QString c = chord.trimmed();
    const int rootLen = noteLength(c, 0);
    if (rootLen == 0)
        return chord;

    const QString root = shiftNote(QStringView(c).left(rootLen), semitones);
    QString result = root;
    const qsizetype slash = c.indexOf(u'/', rootLen);
    if (slash < 0)
        return result + c.mid(rootLen);

    result += c.mid(rootLen, slash - rootLen + 1);
    const int bassLen = noteLength(c, slash + 1);
    if (bassLen == 0)
        return result + c.mid(slash + 1);
    return result + shiftBass(QStringView(c).mid(slash + 1, bassLen), root, semitones) + c.mid(slash + 1 + bassLen);
}

QString transposeChordGroup(const QString &group, int semitones)
{
    // An annotation ("*Coda"): text shown with the chords, never transposed
    if (group.startsWith(u'*'))
        return group.mid(1);
    if (group.contains(u',')) {
        QStringList parts = group.split(u',');
        for (QString &part : parts)
            part = transposeChord(part.trimmed(), semitones);
        return parts.join(QStringLiteral(", "));
    }
    if (!group.contains(u'|')) {
        QStringList chords = group.split(u' ', Qt::SkipEmptyParts);
        for (QString &chord : chords)
            chord = transposeChord(chord, semitones);
        return chords.isEmpty() ? transposeChord(group, semitones) : chords.join(u' ');
    }

    QStringList parts = group.split(u'|');
    if (std::all_of(parts.cbegin(), parts.cend(), [](const QString &part) { return part.trimmed().isEmpty(); }))
        return QStringLiteral("/");
    for (QString &part : parts) {
        QStringList chords = part.split(u' ', Qt::SkipEmptyParts);
        for (QString &chord : chords)
            chord = transposeChord(chord, semitones);
        part = chords.join(u' ');
    }
    return parts.join(QStringLiteral(" | "));
}

QVariantList layout(const QString &lyrics, int semitones)
{
    QVariantList blocks;
    const QStringList parts = lyrics.split(u'{');
    for (qsizetype i = 0; i < parts.size(); ++i) {
        const QString &part = parts[i];
        const qsizetype close = i > 0 ? part.indexOf(u'}') : -1;
        if (close < 0) {
            QVariantMap block = layoutBlock(part, false, QString(), semitones);
            if (!block.value(QStringLiteral("lines")).toList().isEmpty())
                blocks.append(block);
            continue;
        }

        const QString after = part.mid(close + 1);
        const qsizetype newline = after.indexOf(u'\n');
        const QString label = (newline < 0 ? after : after.left(newline)).trimmed();
        blocks.append(layoutBlock(part.left(close), true, label, semitones));

        if (newline >= 0) {
            QVariantMap rest = layoutBlock(after.mid(newline + 1), false, QString(), semitones);
            if (!rest.value(QStringLiteral("lines")).toList().isEmpty())
                blocks.append(rest);
        }
    }
    return blocks;
}

QStringList chordsUsed(const QString &lyrics, int semitones)
{
    static const QRegularExpression chordPattern(QStringLiteral("\\[([^\\]\\n]*)\\]"));

    static const QRegularExpression separators(QStringLiteral("[|,\\s]"));

    QStringList chords;
    auto it = chordPattern.globalMatch(lyrics);
    while (it.hasNext()) {
        const QString group = it.next().captured(1);
        if (group.startsWith(u'*'))
            continue;
        for (const QString &part : group.split(separators)) {
            // Only chord names get a diagram, not holds ("-") or bar marks ("//")
            const QString chord = transposeChord(part.trimmed(), semitones);
            if (noteLength(chord, 0) > 0 && !chords.contains(chord))
                chords.append(chord);
        }
    }
    return chords;
}

QString progressionLine(const QString &progression)
{
    QStringList rows;
    for (const QString &line : progression.split(u'\n')) {
        const QString row = line.simplified();
        if (row.contains(u',') && !row.contains(u'/')) {
            rows.append(u'[' + row + u']');
            continue;
        }
        const QStringList tokens = row.split(u' ', Qt::SkipEmptyParts);
        if (tokens.isEmpty()) {
            rows.append(QString());
            continue;
        }
        // A line that isn't chords, like "Verse" or "Chorus", is shown as a label
        if (!std::all_of(tokens.cbegin(), tokens.cend(), isProgressionToken)) {
            rows.append(row);
            continue;
        }
        rows.append(barRow(tokens));
    }
    return rows.join(u'\n').trimmed();
}

QString gridLine(const QString &line)
{
    static const QRegularExpression barSymbol(QStringLiteral("^(\\|\\|?[.:]?|:\\|\\|?:?|\\|:|\\|\\d+>?)$"));
    QStringList tokens = line.simplified().split(u' ', Qt::SkipEmptyParts);
    if (tokens.isEmpty())
        return {};

    // Text before the first bar is a label, and text after the last bar a comment
    QString margin;
    QString comment;
    const auto isGridBar = [](const QString &token) { return barSymbol.match(token).hasMatch(); };
    const auto first = std::find_if(tokens.cbegin(), tokens.cend(), isGridBar);
    if (first != tokens.cend()) {
        const auto last = std::find_if(tokens.crbegin(), tokens.crend(), isGridBar).base();
        margin = QStringList(tokens.cbegin(), first).join(u' ');
        comment = QStringList(last, tokens.cend()).join(u' ');
        tokens = QStringList(first, last);
    }

    QStringList cells;
    for (const QString &token : tokens) {
        if (isGridBar(token))
            cells.append(token == u'|' ? QStringLiteral("/") : QStringLiteral("//"));
        else if (token == u'.' || token == u'/')
            cells.append(QStringLiteral("-"));
        else
            cells.append(token.split(u'~', Qt::SkipEmptyParts));
    }

    QStringList rows;
    if (!margin.isEmpty())
        rows.append(u"[*" + margin + u']');
    rows.append(barRow(cells));
    if (!comment.isEmpty())
        rows.append(comment);
    return rows.join(u'\n');
}

QString expandProgressionRows(const QString &lyrics)
{
    QStringList lines = lyrics.split(u'\n');
    for (QString &line : lines) {
        const QStringList tokens = line.simplified().split(u' ', Qt::SkipEmptyParts);
        if (std::any_of(tokens.cbegin(), tokens.cend(), isBar)
            && std::any_of(tokens.cbegin(), tokens.cend(), [](const QString &token) { return !isBar(token) && token != u'-'; })
            && std::all_of(tokens.cbegin(), tokens.cend(), isProgressionToken))
            line = barRow(tokens);
    }
    return lines.join(u'\n');
}

QString simplifiedChord(const QString &chord)
{
    // The bass note after a slash doesn't change what the chord is
    const QString name = chord.section(u'/', 0, 0).trimmed();
    const int rootLength = noteLength(name, 0);
    if (rootLength == 0)
        return chord;

    // Minor is "m" or "min", but not "maj", which also starts with an m
    const QString quality = name.mid(rootLength);
    const bool minor = (quality.startsWith(u'm') && !quality.startsWith(QLatin1String("maj")))
                       || quality.startsWith(QLatin1String("min"));
    return name.left(rootLength) + (minor ? QStringLiteral("m") : QString());
}

}
