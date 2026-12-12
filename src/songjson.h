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

// Reads a song library: ChordPro (see chordpro.h), or the older JSON array of songs
SongParseResult parseSongs(const QByteArray &json);
