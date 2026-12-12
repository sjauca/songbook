#include "songjson.h"

#include "chordpro.h"
#include "chordsheet.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>

#include <cmath>
#include <optional>

namespace {

std::optional<Song> songFromJson(const QJsonValue &value)
{
    if (!value.isObject())
        return std::nullopt;
    const QJsonObject obj = value.toObject();

    const QJsonValue title = obj.value(QLatin1String("title"));
    const QJsonValue origin = obj.value(QLatin1String("origin"));
    const QJsonValue capo = obj.value(QLatin1String("capo"));
    const QJsonValue lyrics = obj.value(QLatin1String("song"));
    const QJsonValue strumming = obj.value(QLatin1String("strummingpattern"));
    const QJsonValue progression = obj.value(QLatin1String("progression"));
    const QJsonValue shapes = obj.value(QLatin1String("shapes"));
    const QJsonValue author = obj.value(QLatin1String("author"));
    const QJsonValue type = obj.value(QLatin1String("type"));

    if (!title.isString() || title.toString().trimmed().isEmpty())
        return std::nullopt;
    // Optional: a song doesn't have to have a location
    if (!origin.isUndefined() && !origin.isNull() && !origin.isString())
        return std::nullopt;
    // The capo the song was composed with. Optional: missing means no capo. Players can always
    // move it and transpose, so there's no "variable" capo; the RY app's -1 for that is read as 0.
    if (!capo.isUndefined() && !capo.isNull() && !capo.isDouble())
        return std::nullopt;
    double capoValue = capo.isDouble() ? capo.toDouble() : 0;
    if (capoValue == -1)
        capoValue = 0;
    if (capoValue != std::floor(capoValue) || capoValue < 0 || capoValue > 11)
        return std::nullopt;
    if (!lyrics.isUndefined() && !lyrics.isNull() && !lyrics.isString())
        return std::nullopt;
    if (!strumming.isUndefined() && !strumming.isNull() && !strumming.isString())
        return std::nullopt;
    if (!progression.isUndefined() && !progression.isNull() && !progression.isString())
        return std::nullopt;
    // Six frets, low E to high e: a number, x for a muted string, or alternatives like 0/3
    static const QRegularExpression frets(QStringLiteral("^(([xX]|\\d{1,2})(/\\d{1,2})*\\s+){5}([xX]|\\d{1,2})(/\\d{1,2})*$"));
    if (!shapes.isUndefined() && !shapes.isNull()) {
        if (!shapes.isObject())
            return std::nullopt;
        const QJsonObject shapeObject = shapes.toObject();
        for (auto it = shapeObject.begin(); it != shapeObject.end(); ++it) {
            if (!it.value().isString() || !frets.match(it.value().toString().trimmed()).hasMatch())
                return std::nullopt;
        }
    }
    if (!author.isUndefined() && !author.isNull() && !author.isString())
        return std::nullopt;
    if (!type.isUndefined() && !type.isNull() && !type.isString())
        return std::nullopt;

    Song song;
    song.title = title.toString();
    song.origin = origin.toString();
    song.capo = static_cast<int>(capoValue);
    song.lyrics = ChordSheet::expandProgressionRows(lyrics.toString());
    song.strummingPattern = strumming.toString();
    QStringList progressionLines = progression.toString().split(u'\n');
    for (QString &line : progressionLines)
        line = line.simplified();
    song.progression = progressionLines.join(u'\n').trimmed();
    const QJsonObject shapeObject = shapes.toObject();
    for (auto it = shapeObject.begin(); it != shapeObject.end(); ++it)
        song.shapes.append({it.key(), it.value().toString().simplified()});
    song.author = author.toString().trimmed();
    song.type = type.toString().trimmed();
    return song;
}

}

SongParseResult parseSongs(const QByteArray &json)
{
    // A library is ChordPro unless it's a JSON array (the older format)
    if (!json.trimmed().startsWith('['))
        return parseChordPro(json);

    SongParseResult result;

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        result.error = QStringLiteral("Invalid JSON: %1").arg(parseError.errorString());
        return result;
    }
    if (!doc.isArray()) {
        result.error = QStringLiteral("Expected a JSON array of songs");
        return result;
    }

    const QJsonArray array = doc.array();
    for (const QJsonValue &value : array) {
        if (auto song = songFromJson(value))
            result.songs.append(*song);
        else
            ++result.skipped;
    }

    if (result.songs.isEmpty())
        result.error = QStringLiteral("No valid songs found");
    return result;
}
