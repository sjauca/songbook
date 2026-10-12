#pragma once

#include <QList>
#include <QPair>
#include <QString>

struct Song
{
    QString title;
    QString origin;
    QString author;
    QString type;
    QString lyrics;
    int capo = 0; // the capo the song was composed with, 0-11; 0 for none
    QString strummingPattern;
    QString progression;
    // Guitar fingerings for chords played an unusual way: chord name, then frets from low E to
    // high e separated by spaces ("x 3 2 0 0 0"; "0/3" for either fret)
    QList<QPair<QString, QString>> shapes;
};
