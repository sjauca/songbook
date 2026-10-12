#pragma once

#include <QUrl>

namespace Config {

// The single place where the song library source is defined.
inline const QUrl songSourceUrl{QStringLiteral("https://example.com/songbook/songs.json")};

}
