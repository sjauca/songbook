#include "chordshape.h"

#include <QRegularExpression>

#include <algorithm>
#include <array>

namespace ChordShapes {

namespace {

// Pitch class of a note name ("C", "F#", "Bb") at the start of text, and its length
std::optional<std::pair<int, int>> note(QStringView text)
{
    if (text.isEmpty() || text[0] < u'A' || text[0] > u'G')
        return std::nullopt;
    static constexpr std::array<int, 7> base = {9, 11, 0, 2, 4, 5, 7};
    int pitch = base[text[0].unicode() - 'A'];
    int length = 1;
    if (text.size() > 1 && (text[1] == u'#' || text[1] == u'b')) {
        pitch += text[1] == u'#' ? 1 : -1;
        length = 2;
    }
    return std::pair((pitch + 12) % 12, length);
}

QString normalisedQuality(QString quality)
{
    // Text in brackets: kept only when it's an extension, as in C(add9) or C7(b9)
    static const QRegularExpression brackets(QStringLiteral("\\(([^)]*)\\)"));
    static const QRegularExpression extension(QStringLiteral("^((add|sus|maj|b|#)?\\d+)+$"));
    QString kept;
    auto it = brackets.globalMatch(quality);
    while (it.hasNext()) {
        const QString inner = it.next().captured(1).trimmed();
        if (extension.match(inner).hasMatch())
            kept += inner;
    }
    quality.remove(brackets);
    quality = quality.trimmed() + kept;

    if (quality.startsWith(QLatin1String("min")))
        quality = u'm' + quality.mid(3);
    else if (quality.startsWith(QLatin1String("Maj")) || quality.startsWith(QLatin1String("maj")))
        quality = QStringLiteral("maj") + quality.mid(3);
    else if (quality.startsWith(u'M'))
        quality = QStringLiteral("maj") + quality.mid(1);
    if (quality == QLatin1String("maj"))
        quality.clear();
    if (quality.endsWith(QLatin1String("sus")))
        quality += u'4';
    if (quality == QLatin1String("m7-5") || quality == QStringLiteral("ø") || quality == QStringLiteral("ø7"))
        quality = QStringLiteral("m7b5");
    if (quality == QStringLiteral("°"))
        quality = QStringLiteral("dim");
    return quality;
}

QString key(int root, const QString &quality, int bass)
{
    return QString::number(root) + u':' + quality + u':' + QString::number(bass);
}

}

std::optional<ChordName> parse(const QString &chord)
{
    const QString text = chord.trimmed();
    const auto root = note(text);
    if (!root)
        return std::nullopt;

    ChordName name;
    name.root = root->first;
    QString rest = text.mid(root->second);
    // A slash followed by a note is a bass note; anything else after a slash (G6/4) is part of
    // the quality
    const qsizetype slash = rest.lastIndexOf(u'/');
    if (slash >= 0) {
        const QStringView after = QStringView(rest).mid(slash + 1);
        const auto bass = note(after);
        if (bass && bass->second == after.size()) {
            name.bass = bass->first;
            rest.truncate(slash);
        }
    }
    name.quality = normalisedQuality(rest);
    if (name.bass == name.root)
        name.bass = -1;
    return name;
}

Library::Library(const QHash<QString, ChordShape> &table, const QList<Template> &templates)
    : m_templates(templates)
{
    for (auto it = table.cbegin(); it != table.cend(); ++it) {
        const auto name = parse(it.key());
        Q_ASSERT(name);
        m_table.insert(key(name->root, name->quality, name->bass), it.value());
        m_tableChords.append(it.key());
    }
    m_tableChords.sort();
}

std::optional<ChordShape> Library::shape(const QString &chord) const
{
    const auto name = parse(chord);
    if (!name)
        return std::nullopt;
    return shape(*name);
}

std::optional<ChordShape> Library::shape(const ChordName &chord) const
{
    if (chord.bass >= 0) {
        const auto it = m_table.constFind(key(chord.root, chord.quality, chord.bass));
        if (it != m_table.constEnd())
            return *it;
    }
    return plainShape(chord.root, chord.quality);
}

std::optional<ChordShape> Library::plainShape(int root, const QString &quality) const
{
    const auto it = m_table.constFind(key(root, quality, -1));
    if (it != m_table.constEnd())
        return *it;

    const Template *best = nullptr;
    int bestFret = 0;
    for (const Template &shape : m_templates) {
        if (shape.quality != quality)
            continue;
        const int fret = ((root - shape.rootAtZero) % 12 + 12) % 12;
        if (!best || fret < bestFret) {
            best = &shape;
            bestFret = fret;
        }
    }
    if (!best)
        return std::nullopt;
    return place(*best, bestFret);
}

QStringList Library::tableChords() const
{
    return m_tableChords;
}

ChordShape place(const Template &shape, int fret)
{
    ChordShape placed;
    for (qsizetype i = 0; i < shape.offsets.size(); ++i) {
        const int offset = shape.offsets[i];
        placed.frets.append(offset < 0 ? -1 : offset + fret);
        // At fret 0 the barre is the nut: those strings are open, and every other finger moves
        // down one, so the shape uses fingers 1–3 as an open chord would
        const int finger = i < shape.fingers.size() ? shape.fingers[i] : 0;
        placed.fingers.append(fret > 0 || offset <= 0 ? (fret > 0 ? finger : 0) : finger - 1);
    }
    return placed;
}

std::optional<ChordShape> parseFrets(const QString &frets, int strings)
{
    const QStringList values = frets.simplified().split(u' ', Qt::SkipEmptyParts);
    if (values.size() != strings)
        return std::nullopt;
    ChordShape shape;
    for (const QString &value : values) {
        if (value.compare(QLatin1String("x"), Qt::CaseInsensitive) == 0) {
            shape.frets.append(-1);
            continue;
        }
        bool number = false;
        const int fret = value.section(u'/', 0, 0).toInt(&number);
        if (!number || fret < 0 || fret > 24)
            return std::nullopt;
        shape.frets.append(fret);
    }
    return shape;
}

DiagramWindow window(const ChordShape &shape)
{
    int lowest = 0;
    int highest = 0;
    for (int fret : shape.frets) {
        if (fret <= 0)
            continue;
        lowest = lowest == 0 ? fret : std::min(lowest, fret);
        highest = std::max(highest, fret);
    }
    if (highest <= 4)
        return {1, 4};
    return {lowest, std::max(4, highest - lowest + 1)};
}

}
