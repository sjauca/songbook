#include "songsearch.h"

#include <QRegularExpression>
#include <QStringList>

namespace SongSearch {

QString fold(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_D);
    QString folded;
    folded.reserve(decomposed.size());
    bool pendingSpace = false;
    for (const QChar c : decomposed) {
        if (c.category() == QChar::Mark_NonSpacing)
            continue;
        if (c == u'\'' || c == u'‘' || c == u'’' || c == u'ʼ' || c == u'`')
            continue;
        if (c.isSpace()) {
            pendingSpace = !folded.isEmpty();
            continue;
        }
        if (pendingSpace) {
            folded.append(u' ');
            pendingSpace = false;
        }
        folded.append(c.toCaseFolded());
    }
    return folded;
}

QString plainLyrics(const QString &lyrics)
{
    static const QRegularExpression chordMarker(QStringLiteral("\\[[^\\]\\n]*\\]"));
    QString plain = lyrics;
    plain.remove(chordMarker);
    plain.remove(u'{');
    plain.remove(u'}');
    return plain;
}

QString matchingLine(const QString &lyrics, const QString &query)
{
    const QString needle = fold(query);
    if (needle.isEmpty())
        return {};
    const QStringList lines = plainLyrics(lyrics).split(u'\n');
    for (const QString &line : lines) {
        if (fold(line).contains(needle))
            return line.simplified();
    }
    return {};
}

}
