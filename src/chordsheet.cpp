#include "chordsheet.h"

#include <QRegularExpression>
#include <QVariantMap>

#include <algorithm>
#include <array>

namespace {

const std::array<QLatin1StringView, 12> kKeys = {
    QLatin1StringView("C"), QLatin1StringView("C#"), QLatin1StringView("D"), QLatin1StringView("D#"),
    QLatin1StringView("E"), QLatin1StringView("F"), QLatin1StringView("F#"), QLatin1StringView("G"),
    QLatin1StringView("G#"), QLatin1StringView("A"), QLatin1StringView("A#"), QLatin1StringView("B"),
};

int noteLength(const QString &s, qsizetype pos)
{
    if (pos >= s.size() || s[pos] < u'A' || s[pos] > u'G')
        return 0;
    if (pos + 1 < s.size() && (s[pos + 1] == u'#' || s[pos + 1] == u'b'))
        return 2;
    return 1;
}

QString shiftNote(QStringView note, int semitones)
{
    static constexpr std::array<int, 7> base = {9, 11, 0, 2, 4, 5, 7};
    int index = base[note[0].unicode() - 'A'];
    if (note.size() > 1)
        index += note[1] == u'#' ? 1 : -1;
    return kKeys[((index + semitones) % 12 + 12) % 12];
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

    for (const Piece &piece : splitPieces(line, semitones)) {
        hasChords = hasChords || !piece.chord.isEmpty();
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

    return {{QStringLiteral("hasChords"), hasChords}, {QStringLiteral("words"), words}};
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

    QString result = shiftNote(QStringView(c).left(rootLen), semitones);
    const qsizetype slash = c.indexOf(u'/', rootLen);
    if (slash < 0)
        return result + c.mid(rootLen);

    result += c.mid(rootLen, slash - rootLen + 1);
    const int bassLen = noteLength(c, slash + 1);
    if (bassLen == 0)
        return result + c.mid(slash + 1);
    return result + shiftNote(QStringView(c).mid(slash + 1, bassLen), semitones) + c.mid(slash + 1 + bassLen);
}

QString transposeChordGroup(const QString &group, int semitones)
{
    if (group.contains(u',')) {
        QStringList parts = group.split(u',');
        for (QString &part : parts)
            part = transposeChord(part.trimmed(), semitones);
        return parts.join(QStringLiteral(", "));
    }
    if (!group.contains(u'|'))
        return transposeChord(group, semitones);

    QStringList parts = group.split(u'|');
    if (std::all_of(parts.cbegin(), parts.cend(), [](const QString &part) { return part.trimmed().isEmpty(); }))
        return QStringLiteral("/");
    for (QString &part : parts)
        part = transposeChord(part.trimmed(), semitones);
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

    static const QRegularExpression separators(QStringLiteral("[|,]"));

    QStringList chords;
    auto it = chordPattern.globalMatch(lyrics);
    while (it.hasNext()) {
        const QString group = it.next().captured(1);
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
    static const QRegularExpression chordName(QStringLiteral(
        "^[A-G][#b]?(m|M|maj|min|dim|aug|sus|add)?\\d*((sus|add|maj|b|#)\\d+)*(\\([^)]*\\))?(/[A-G][#b]?)?$"));
    const auto isBar = [](const QString &token) { return token == u'/' || token == QLatin1String("//"); };

    QStringList rows;
    for (const QString &line : progression.split(u'\n')) {
        const QString row = line.simplified();
        if (row.contains(u',') && !row.contains(u'/')) {
            rows.append(u'[' + row + u']');
            continue;
        }
        QStringList tokens = row.split(u' ', Qt::SkipEmptyParts);
        if (tokens.isEmpty()) {
            rows.append(QString());
            continue;
        }
        // A line that isn't chords, like "Verse" or "Chorus", is shown as a label
        const bool chords = std::all_of(tokens.cbegin(), tokens.cend(), [&](const QString &token) {
            return isBar(token) || token == u'-' || chordName.match(token).hasMatch();
        });
        if (!chords) {
            rows.append(row);
            continue;
        }
        if (!isBar(tokens.first()))
            tokens.prepend(QStringLiteral("/"));
        if (!isBar(tokens.last()))
            tokens.append(QStringLiteral("/"));
        QStringList markers;
        for (const QString &token : tokens)
            markers.append(token == u'/' ? QStringLiteral("[ | ]") : u'[' + token + u']');
        rows.append(markers.join(u' '));
    }
    return rows.join(u'\n').trimmed();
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

QString shapeTable(const QList<QPair<QString, QString>> &shapes, const QStringList &order)
{
    if (shapes.isEmpty())
        return {};
    QList<QPair<QString, QString>> sorted = shapes;
    std::stable_sort(sorted.begin(), sorted.end(), [&](const auto &a, const auto &b) {
        const qsizetype ia = order.indexOf(a.first), ib = order.indexOf(b.first);
        return (ia < 0 ? order.size() : ia) < (ib < 0 ? order.size() : ib);
    });

    static const QStringList strings = {QStringLiteral("e"), QStringLiteral("B"), QStringLiteral("G"),
                                        QStringLiteral("D"), QStringLiteral("A"), QStringLiteral("E")};
    const auto centred = [](const QString &text, qsizetype width) {
        const qsizetype left = (width - text.size()) / 2;
        return QString(left, u' ') + text + QString(width - text.size() - left, u' ');
    };

    QStringList rows(strings.size() + 1, QStringLiteral(" "));
    for (const auto &[chord, frets] : sorted) {
        QStringList high = frets.split(u' ', Qt::SkipEmptyParts);
        std::reverse(high.begin(), high.end());
        qsizetype width = chord.size();
        for (const QString &fret : high)
            width = std::max(width, fret.size());
        rows[0] += QStringLiteral("   ") + centred(chord, width);
        for (qsizetype i = 0; i < strings.size(); ++i)
            rows[i + 1] += QStringLiteral("   ") + centred(i < high.size() ? high[i] : QString(), width);
    }
    for (qsizetype i = 0; i < strings.size(); ++i)
        rows[i + 1].replace(0, 1, strings[i]);
    for (QString &row : rows)
        row = row.trimmed().isEmpty() ? QString() : QString(row).remove(QRegularExpression(QStringLiteral("\\s+$")));
    return rows.join(u'\n');
}

QString diagramFileName(const QString &chord)
{
    return QString(chord).replace(u'/', u'-') + QStringLiteral(".png");
}

}
