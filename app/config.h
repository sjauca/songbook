#pragma once

#include <QUrl>

namespace Config {

// The single place where the song library source is defined: the copy of
// resources/data/songs.cho that the GitHub Pages deploy (.github/workflows/pages.yml) publishes
// next to the web version. Installed apps keep this URL, so its path must not change.
inline const QUrl songSourceUrl{QStringLiteral("https://sjauca.github.io/songbook/songs.cho")};

}
