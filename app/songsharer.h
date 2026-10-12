#pragma once

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Shares a song as a PDF through the platform's share sheet, so it can be sent to someone
// who doesn't have the app. The PDF shows the song as currently set up on the song page:
// transposed, at the chosen capo, with or without chords, with chord diagrams for the
// selected instrument.
class SongSharer : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit SongSharer(QObject *parent = nullptr);

    // song is SongLibrary::song()'s map. semitones is the total chord shift on the page
    // (capo change plus transpose); capo is the capo the shown chords are played at;
    // instrument is "guitar" or "ukulele", for the chord diagrams.
    // Returns false if the PDF couldn't be written or the share sheet couldn't be opened.
    Q_INVOKABLE bool share(const QVariantMap &song, int semitones, int capo, bool hideChords, const QString &instrument);

    // Writes the PDF and returns its path, or an empty string on failure. Separate from
    // share() so the PDF can be produced without opening anything.
    static QString writePdf(const QVariantMap &song, int semitones, int capo, bool hideChords, const QString &instrument);

private:
    static bool shareFile(const QString &path, const QString &title);
};
