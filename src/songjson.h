#pragma once

#include "song.h"

#include <QByteArray>
#include <QList>
#include <QString>

struct SongParseResult
{
    QList<Song> songs;
    int skipped = 0;
    QString error;
};

SongParseResult parseSongs(const QByteArray &json);
