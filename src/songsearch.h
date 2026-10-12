#pragma once

#include <QString>

namespace SongSearch {

// Lowercases, strips accents and apostrophes, and collapses whitespace, so that
// "Bahá'u'lláh" and "bahaullah" compare equal.
QString fold(const QString &text);

// The lyrics as plain text: chord markers and repeat braces removed.
QString plainLyrics(const QString &lyrics);

// The first lyric line containing the query, as plain text, or empty if no single line does
// (for example when the match spans a line break).
QString matchingLine(const QString &lyrics, const QString &query);

}
