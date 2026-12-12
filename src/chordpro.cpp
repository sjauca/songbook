#include "chordpro.h"

#include "chordsheet.h"

#include <QHash>
#include <QRegularExpression>
#include <QStringList>

#include <optional>

namespace {

struct Directive
{
    QString name;
    QString value;
    QString label;
};

std::optional<Directive> directive(const QString &line)
{
    static const QRegularExpression pattern(QStringLiteral("^\\s*\\{\\s*([A-Za-z_][\\w-]*)\\s*(.*?)\\s*\\}\\s*$"));
    static const QRegularExpression labelAttribute(QStringLiteral("\\blabel\\s*=\\s*(\"([^\"]*)\"|'([^']*)')"));
    const QRegularExpressionMatch match = pattern.match(line);
    if (!match.hasMatch())
        return std::nullopt;

    Directive result;
    result.name = match.captured(1).toLower();
    QString rest = match.captured(2);
    if (rest.startsWith(u':'))
        rest = rest.mid(1).trimmed();
    const QRegularExpressionMatch label = labelAttribute.match(rest);
    if (label.hasMatch())
        result.label = label.captured(2) + label.captured(3);
    else
        result.value = rest;
    return result;
}

QString canonicalName(const QString &name)
{
    static const QHash<QString, QString> aliases = {
        {QStringLiteral("t"), QStringLiteral("title")},
        {QStringLiteral("c"), QStringLiteral("comment")},
        {QStringLiteral("ci"), QStringLiteral("comment")},
        {QStringLiteral("cb"), QStringLiteral("comment")},
        {QStringLiteral("comment_italic"), QStringLiteral("comment")},
        {QStringLiteral("comment_box"), QStringLiteral("comment")},
        {QStringLiteral("highlight"), QStringLiteral("comment")},
        {QStringLiteral("ns"), QStringLiteral("new_song")},
        {QStringLiteral("soc"), QStringLiteral("start_of_chorus")},
        {QStringLiteral("eoc"), QStringLiteral("end_of_chorus")},
        {QStringLiteral("sov"), QStringLiteral("start_of_verse")},
        {QStringLiteral("eov"), QStringLiteral("end_of_verse")},
        {QStringLiteral("sob"), QStringLiteral("start_of_bridge")},
        {QStringLiteral("eob"), QStringLiteral("end_of_bridge")},
        {QStringLiteral("sog"), QStringLiteral("start_of_grid")},
        {QStringLiteral("eog"), QStringLiteral("end_of_grid")},
        {QStringLiteral("sot"), QStringLiteral("start_of_tab")},
        {QStringLiteral("eot"), QStringLiteral("end_of_tab")},
    };
    return aliases.value(name, name);
}

// "Cmaj7 base-fret 1 frets x 3 2 0 0 0 fingers 0 3 2 0 0 0" as ("Cmaj7", "x 3 2 0 0 0"), frets
// counted from the nut. Only six-string shapes are kept.
std::optional<QPair<QString, QString>> defineShape(const QString &value)
{
    const QStringList tokens = value.simplified().split(u' ', Qt::SkipEmptyParts);
    if (tokens.size() < 2)
        return std::nullopt;
    int baseFret = 1;
    QStringList frets;
    for (qsizetype i = 1; i < tokens.size(); ++i) {
        if (tokens[i] == QLatin1String("base-fret") && i + 1 < tokens.size()) {
            baseFret = tokens[++i].toInt();
        } else if (tokens[i] == QLatin1String("frets")) {
            while (i + 1 < tokens.size() && frets.size() < 6) {
                const QString fret = tokens[i + 1];
                bool number = false;
                const int value = fret.toInt(&number);
                if (fret.compare(QLatin1String("x"), Qt::CaseInsensitive) == 0 || fret == u'N' || value == -1) {
                    frets.append(QStringLiteral("x"));
                } else if (number && value >= 0) {
                    frets.append(QString::number(value == 0 ? 0 : value + baseFret - 1));
                } else {
                    break;
                }
                ++i;
            }
        }
    }
    if (frets.size() != 6 || baseFret < 1)
        return std::nullopt;
    return QPair<QString, QString>(tokens.first(), frets.join(u' '));
}

// Chords written next to each other ("[Em][*|][C]") are one group, as this app writes two chords
// on one spot ("[Em | C]"). Groups with other annotations are left as they are.
QString joinAdjacentChords(const QString &line)
{
    static const QRegularExpression run(QStringLiteral("(\\[[^\\[\\]]*\\]){2,}"));
    static const QRegularExpression group(QStringLiteral("\\[([^\\[\\]]*)\\]"));
    QString result;
    qsizetype done = 0;
    auto runs = run.globalMatch(line);
    while (runs.hasNext()) {
        const QRegularExpressionMatch match = runs.next();
        QStringList parts;
        bool joinable = true;
        auto groups = group.globalMatch(match.captured(0));
        while (groups.hasNext()) {
            const QString part = groups.next().captured(1).trimmed();
            if (part == QLatin1String("*|"))
                parts.append(QStringLiteral("|"));
            else if (part.isEmpty() || part.startsWith(u'*'))
                joinable = false;
            else
                parts.append(part);
        }
        result += line.mid(done, match.capturedStart() - done);
        result += joinable ? u'[' + parts.join(u' ') + u']' : match.captured(0);
        done = match.capturedEnd();
    }
    return result + line.mid(done);
}

// Braces mark repeat boxes in the app's own markup, so any left in lyrics become parentheses
QString lyricLine(const QString &line)
{
    QString text = joinAdjacentChords(line);
    text.replace(u'{', u'(');
    text.replace(u'}', u')');
    return text;
}

QString trimmedLines(QStringList lines)
{
    while (!lines.isEmpty() && lines.first().trimmed().isEmpty())
        lines.removeFirst();
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
        lines.removeLast();
    return lines.join(u'\n');
}

class Reader
{
public:
    SongParseResult result;

    void line(const QString &text)
    {
        if (text.startsWith(u'#'))
            return;
        if (const auto d = directive(text)) {
            handle(*d);
            return;
        }
        if (m_section == QLatin1String("grid")) {
            m_sectionLines.append(ChordSheet::gridLine(text));
            return;
        }
        (m_section.isEmpty() ? m_body : m_sectionLines).append(lyricLine(text));
    }

    void finish()
    {
        endSection();
        const QString lyrics = trimmedLines(m_body);
        if (!m_song.title.isEmpty()) {
            m_song.lyrics = ChordSheet::expandProgressionRows(lyrics);
            result.songs.append(m_song);
        } else if (!lyrics.isEmpty()) {
            ++result.skipped;
        }
        m_song = Song();
        m_body.clear();
        m_lastChorus.clear();
    }

private:
    void handle(const Directive &d)
    {
        const QString name = canonicalName(d.name);
        if (name == QLatin1String("new_song")) {
            finish();
        } else if (name == QLatin1String("title")) {
            // Files that leave out {new_song} still start each song with its title
            if (!m_song.title.isEmpty() && !trimmedLines(m_body).isEmpty())
                finish();
            m_song.title = d.value.trimmed();
        } else if (name == QLatin1String("artist") || name == QLatin1String("lyricist")) {
            if (m_song.author.isEmpty() || name == QLatin1String("lyricist"))
                m_song.author = d.value.trimmed();
        } else if (name == QLatin1String("capo")) {
            bool ok = false;
            const int capo = d.value.toInt(&ok);
            if (ok && capo >= 0 && capo <= 11)
                m_song.capo = capo;
        } else if (name == QLatin1String("meta")) {
            const qsizetype space = d.value.indexOf(u' ');
            const QString key = d.value.left(space).toLower();
            const QString value = space < 0 ? QString() : d.value.mid(space + 1).trimmed();
            if (key == QLatin1String("type"))
                m_song.type = value;
            else if (key == QLatin1String("origin"))
                m_song.origin = value;
            else if (key == QLatin1String("strumming"))
                m_song.strummingPattern = value;
            else if (key == QLatin1String("artist") || key == QLatin1String("lyricist") || key == QLatin1String("capo"))
                handle({key, value, {}});
        } else if (name == QLatin1String("define") || name == QLatin1String("chord")) {
            if (const auto shape = defineShape(d.value))
                m_song.shapes.append(*shape);
        } else if (name == QLatin1String("comment")) {
            (m_section.isEmpty() ? m_body : m_sectionLines).append(lyricLine(d.value));
        } else if (name == QLatin1String("chorus")) {
            if (!m_lastChorus.isEmpty())
                m_body.append(m_lastChorus);
        } else if (name.startsWith(QLatin1String("start_of_"))) {
            endSection();
            m_section = name.mid(9);
            m_sectionLabel = d.label.isEmpty() && m_section != QLatin1String("grid") ? d.value : d.label;
        } else if (name.startsWith(QLatin1String("end_of_"))) {
            endSection();
        }
    }

    void endSection()
    {
        if (m_section.isEmpty())
            return;
        static const QRegularExpression repeat(QStringLiteral("^x\\d+$"), QRegularExpression::CaseInsensitiveOption);
        const QString section = m_section;
        const QString label = m_sectionLabel.trimmed();
        const QString content = trimmedLines(m_sectionLines);
        m_section.clear();
        m_sectionLabel.clear();
        m_sectionLines.clear();

        if (section == QLatin1String("grid")) {
            if (!label.isEmpty())
                m_body.append(u"[*" + label + u']');
            m_body.append(content);
        } else if (section == QLatin1String("chorus") || repeat.match(label).hasMatch()) {
            // Repeats and choruses are drawn as a shaded box with their label
            if (content.isEmpty())
                return;
            const QString box = u'{' + content + u'}'
                + (label.isEmpty() && section == QLatin1String("chorus") ? QStringLiteral("Chorus") : label);
            m_body.append(box);
            if (section == QLatin1String("chorus"))
                m_lastChorus = box;
        } else {
            if (!label.isEmpty())
                m_body.append(label);
            m_body.append(content);
        }
    }

    Song m_song;
    QStringList m_body;
    QString m_section;
    QString m_sectionLabel;
    QStringList m_sectionLines;
    QString m_lastChorus;
};

}

SongParseResult parseChordPro(const QByteArray &text)
{
    QString content = QString::fromUtf8(text);
    if (content.startsWith(QChar(0xFEFF)))
        content.remove(0, 1);

    Reader reader;
    const QString start = content.left(200).trimmed().toLower();
    if (start.startsWith(QLatin1String("<!doctype")) || start.startsWith(QLatin1String("<html"))) {
        reader.result.error = QStringLiteral("Got a web page instead of a song library (is the file shared publicly?)");
        return reader.result;
    }

    content.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    for (const QString &line : content.split(u'\n'))
        reader.line(line);
    reader.finish();

    if (reader.result.songs.isEmpty())
        reader.result.error = QStringLiteral("No valid songs found");
    return reader.result;
}
