#include "songlibrary.h"

#include "chordsheet.h"
#include "config.h"
#include "guitar.h"
#include "songjson.h"
#include "songsearch.h"
#include "ukulele.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <chrono>

namespace {

const QString kBundledSongsPath = QStringLiteral(":/resources/data/songs.cho");

// A shape as { frets, fingers, baseFret, fretCount } for ChordDiagram.qml, or an empty map
QVariantMap shapeMap(const std::optional<ChordShape> &shape)
{
    if (!shape)
        return {};
    const auto toList = [](const QList<int> &values) {
        QVariantList list;
        for (int value : values)
            list.append(value);
        return list;
    };
    const DiagramWindow window = ChordShapes::window(*shape);
    return {
        {QStringLiteral("frets"), toList(shape->frets)},
        {QStringLiteral("fingers"), toList(shape->fingers)},
        {QStringLiteral("baseFret"), window.baseFret},
        {QStringLiteral("fretCount"), window.fretCount},
    };
}

QString originPart(const QString &origin, int part)
{
    return origin.section(u'-', part, part).trimmed();
}

QString songCountText(qsizetype count)
{
    return count == 1 ? QStringLiteral("1 song") : QStringLiteral("%1 songs").arg(count);
}

QString skippedText(int skipped)
{
    return skipped > 0 ? QStringLiteral(", %1 invalid skipped").arg(skipped) : QString();
}

template<typename Field>
QStringList distinctSorted(const QList<Song> &songs, Field field)
{
    QStringList options;
    for (const Song &song : songs) {
        const QString value = field(song);
        if (!value.isEmpty() && !options.contains(value))
            options.append(value);
    }
    options.sort(Qt::CaseInsensitive);
    return options;
}

}

SongLibrary::SongLibrary(QObject *parent)
    : QAbstractListModel(parent)
{
    loadInitialSongs();
}

int SongLibrary::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_visible.size());
}

QVariant SongLibrary::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const Song &song = m_songs[m_visible[index.row()]];
    switch (role) {
    case TitleRole:
        return song.title;
    case OriginRole:
        return song.origin;
    case AuthorRole:
        return song.author;
    case TypeRole:
        return song.type;
    case SnippetRole:
        return m_snippets.value(index.row());
    default:
        return {};
    }
}

QHash<int, QByteArray> SongLibrary::roleNames() const
{
    return {
        {TitleRole, "title"}, {OriginRole, "origin"}, {AuthorRole, "author"}, {TypeRole, "type"}, {SnippetRole, "snippet"},
    };
}

void SongLibrary::setSearchText(const QString &text)
{
    if (m_searchText == text)
        return;
    m_searchText = text;
    emit searchTextChanged();
    stopRandom();
    rebuildVisible();
}

void SongLibrary::toggleType(const QString &type)
{
    if (!m_typeFilters.removeOne(type))
        m_typeFilters.append(type);
    emit typeFiltersChanged();
    filtersChanged();
}

void SongLibrary::toggleAuthor(const QString &author)
{
    if (!m_authorFilters.removeOne(author))
        m_authorFilters.append(author);
    emit authorFiltersChanged();
    filtersChanged();
}

void SongLibrary::setOriginFilter(const QString &origin)
{
    if (m_originFilter == origin)
        return;
    m_originFilter = origin;
    m_subFilter.clear();
    emit originFilterChanged();
    emit subFilterChanged();
    emit subOptionsChanged();
    filtersChanged();
}

void SongLibrary::setSubFilter(const QString &sub)
{
    if (m_subFilter == sub)
        return;
    m_subFilter = sub;
    emit subFilterChanged();
    filtersChanged();
}

int SongLibrary::activeFilterCount() const
{
    // Counts selected values rather than fields, so two selected types count as 2
    return static_cast<int>(m_typeFilters.size() + m_authorFilters.size()) + int(!m_originFilter.isEmpty())
           + int(!m_subFilter.isEmpty());
}

QStringList SongLibrary::typeOptions() const
{
    return distinctSorted(m_songs, [](const Song &song) { return song.type; });
}

QStringList SongLibrary::authorOptions() const
{
    return distinctSorted(m_songs, [](const Song &song) { return song.author; });
}

QStringList SongLibrary::originOptions() const
{
    return distinctSorted(m_songs, [](const Song &song) { return originPart(song.origin, 0); });
}

QStringList SongLibrary::subOptions() const
{
    QStringList options;
    if (m_originFilter.isEmpty())
        return options;
    for (const Song &song : m_songs) {
        if (originPart(song.origin, 0) != m_originFilter)
            continue;
        const QString sub = originPart(song.origin, 1);
        if (!sub.isEmpty() && !options.contains(sub))
            options.append(sub);
    }
    options.sort(Qt::CaseInsensitive);
    return options;
}

QVariantMap SongLibrary::song(int row) const
{
    if (row < 0 || row >= m_visible.size())
        return {};
    const Song &song = m_songs[m_visible[row]];
    return {
        {QStringLiteral("title"), song.title},
        {QStringLiteral("origin"), song.origin},
        {QStringLiteral("author"), song.author},
        {QStringLiteral("type"), song.type},
        {QStringLiteral("lyrics"), song.lyrics},
        {QStringLiteral("capo"), song.capo},
        {QStringLiteral("strummingPattern"), song.strummingPattern},
        {QStringLiteral("progression"), song.progression},
        {QStringLiteral("fretShapes"), fretShapes(song.shapes)},
    };
}

// Picks from what the search and filters currently show, avoiding the song just picked
void SongLibrary::pickRandom()
{
    QList<int> candidates = matchingSongs();
    if (randomActive() && candidates.size() > 1)
        candidates.removeOne(m_randomIndex);
    if (candidates.isEmpty())
        return;

    const bool wasActive = randomActive();
    m_randomIndex = candidates[QRandomGenerator::global()->bounded(candidates.size())];
    if (!wasActive)
        emit randomActiveChanged();
    rebuildVisible();
}

void SongLibrary::clearRandom()
{
    if (!randomActive())
        return;
    stopRandom();
    rebuildVisible();
}

void SongLibrary::clearFilters()
{
    if (activeFilterCount() == 0)
        return;
    if (!m_typeFilters.isEmpty()) {
        m_typeFilters.clear();
        emit typeFiltersChanged();
    }
    if (!m_authorFilters.isEmpty()) {
        m_authorFilters.clear();
        emit authorFiltersChanged();
    }
    if (!m_originFilter.isEmpty()) {
        m_originFilter.clear();
        emit originFilterChanged();
        emit subOptionsChanged();
    }
    if (!m_subFilter.isEmpty()) {
        m_subFilter.clear();
        emit subFilterChanged();
    }
    filtersChanged();
}

void SongLibrary::sync()
{
    if (m_reply)
        return;

    QNetworkRequest request(Config::songSourceUrl);
    request.setTransferTimeout(std::chrono::seconds(20));
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    m_reply = m_network.get(request);
    connect(m_reply, &QNetworkReply::finished, this, &SongLibrary::onSyncFinished);
    emit syncingChanged();
    setStatus(QStringLiteral("Syncing…"));
}

QVariantList SongLibrary::sheet(const QString &lyrics, int semitones) const
{
    return ChordSheet::layout(lyrics, semitones);
}

QStringList SongLibrary::chordsUsed(const QString &lyrics, int semitones) const
{
    return ChordSheet::chordsUsed(lyrics, semitones);
}

QString SongLibrary::progressionLine(const QString &progression) const
{
    return ChordSheet::progressionLine(progression);
}

QVariantMap SongLibrary::guitarShape(const QString &chord, const QVariantMap &songShapes) const
{
    return shapeMap(Guitar::shape(chord, songShapeList(songShapes)));
}

QString SongLibrary::simplifiedChord(const QString &chord) const
{
    return ChordSheet::simplifiedChord(chord);
}

QVariantMap SongLibrary::ukuleleShape(const QString &chord) const
{
    return shapeMap(Ukulele::shape(chord));
}

QVariantMap SongLibrary::fretShapes(const QList<QPair<QString, QString>> &shapes)
{
    QVariantMap map;
    for (const auto &[chord, frets] : shapes)
        map.insert(chord, frets);
    return map;
}

QList<QPair<QString, QString>> SongLibrary::songShapeList(const QVariantMap &fretShapes)
{
    QList<QPair<QString, QString>> shapes;
    for (auto it = fretShapes.cbegin(); it != fretShapes.cend(); ++it)
        shapes.append({it.key(), it.value().toString()});
    return shapes;
}

void SongLibrary::loadInitialSongs()
{
    QFile cache(cachePath());
    if (cache.open(QIODevice::ReadOnly)) {
        SongParseResult result = parseSongs(cache.readAll());
        if (result.error.isEmpty()) {
            const QDateTime synced = QFileInfo(cache).lastModified();
            const qsizetype count = result.songs.size();
            setSongs(std::move(result.songs));
            setStatus(QStringLiteral("Last synced %1 · %2%3")
                          .arg(QLocale().toString(synced, QLocale::ShortFormat), songCountText(count),
                               skippedText(result.skipped)));
            return;
        }
        qWarning("Ignoring unreadable song cache: %s", qPrintable(result.error));
    }

    QFile bundled(kBundledSongsPath);
    if (!bundled.open(QIODevice::ReadOnly)) {
        setStatus(QStringLiteral("Bundled songs missing"));
        return;
    }
    SongParseResult result = parseSongs(bundled.readAll());
    if (!result.error.isEmpty()) {
        setStatus(QStringLiteral("Bundled songs invalid: %1").arg(result.error));
        return;
    }
    const qsizetype count = result.songs.size();
    setSongs(std::move(result.songs));
    setStatus(QStringLiteral("Built-in songs · %1%2").arg(songCountText(count), skippedText(result.skipped)));
}

void SongLibrary::setSongs(QList<Song> songs)
{
    std::stable_sort(songs.begin(), songs.end(), [](const Song &a, const Song &b) {
        return a.title.compare(b.title, Qt::CaseInsensitive) < 0;
    });
    m_songs = std::move(songs);

    // Folded once per library load, so searching doesn't refold every song on every keystroke
    m_searchKeys.clear();
    m_searchKeys.reserve(m_songs.size());
    for (const Song &song : std::as_const(m_songs))
        m_searchKeys.append({SongSearch::fold(song.title), SongSearch::fold(SongSearch::plainLyrics(song.lyrics))});

    // Drop selections that no longer exist in the new library, or they would filter out everything
    const auto pruneSelection = [](QStringList &selected, const QStringList &options) {
        return selected.removeIf([&options](const QString &value) { return !options.contains(value); }) > 0;
    };
    if (pruneSelection(m_typeFilters, typeOptions()))
        emit typeFiltersChanged();
    if (pruneSelection(m_authorFilters, authorOptions()))
        emit authorFiltersChanged();

    const QStringList origins = originOptions();
    if (!m_originFilter.isEmpty() && !origins.contains(m_originFilter)) {
        m_originFilter.clear();
        emit originFilterChanged();
    }
    if (!m_subFilter.isEmpty() && !subOptions().contains(m_subFilter)) {
        m_subFilter.clear();
        emit subFilterChanged();
    }
    stopRandom();

    emit songsChanged();
    emit subOptionsChanged();
    emit activeFilterCountChanged();
    rebuildVisible();
}

bool SongLibrary::passesFilters(const Song &song) const
{
    if (!m_typeFilters.isEmpty() && !m_typeFilters.contains(song.type))
        return false;
    if (!m_authorFilters.isEmpty() && !m_authorFilters.contains(song.author))
        return false;
    if (!m_originFilter.isEmpty() && originPart(song.origin, 0) != m_originFilter)
        return false;
    if (!m_subFilter.isEmpty() && originPart(song.origin, 1) != m_subFilter)
        return false;
    return true;
}

// Songs passing the filters and the search: title matches first, then lyric matches.
// If given, snippets receives the matching lyric line for each lyric match, and an empty
// string for each title match, in the same order as the result.
QList<int> SongLibrary::matchingSongs(QStringList *snippets) const
{
    const QString needle = SongSearch::fold(m_searchText);
    QList<int> titleMatches;
    QList<int> lyricMatches;
    QStringList lyricSnippets;

    for (int i = 0; i < m_songs.size(); ++i) {
        if (!passesFilters(m_songs[i]))
            continue;
        if (needle.isEmpty() || m_searchKeys[i].title.contains(needle)) {
            titleMatches.append(i);
        } else if (m_searchKeys[i].lyrics.contains(needle)) {
            lyricMatches.append(i);
            if (snippets)
                lyricSnippets.append(SongSearch::matchingLine(m_songs[i].lyrics, m_searchText));
        }
    }

    if (snippets) {
        *snippets = QStringList(titleMatches.size(), QString());
        *snippets += lyricSnippets;
    }
    return titleMatches + lyricMatches;
}

// A random pick ends when the filters change, so the list shows the new results
void SongLibrary::filtersChanged()
{
    emit activeFilterCountChanged();
    stopRandom();
    rebuildVisible();
}

void SongLibrary::stopRandom()
{
    if (m_randomIndex < 0)
        return;
    m_randomIndex = -1;
    emit randomActiveChanged();
}

void SongLibrary::rebuildVisible()
{
    const qsizetype previousCount = m_visible.size();
    beginResetModel();
    if (m_randomIndex >= 0) {
        m_visible = {m_randomIndex};
        m_snippets = {QString()};
    } else {
        m_visible = matchingSongs(&m_snippets);
    }
    endResetModel();
    if (m_visible.size() != previousCount)
        emit countChanged();
}

void SongLibrary::setStatus(const QString &status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}

void SongLibrary::onSyncFinished()
{
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->deleteLater();
    emit syncingChanged();

    if (reply->error() != QNetworkReply::NoError) {
        setStatus(QStringLiteral("Sync failed: %1").arg(reply->errorString()));
        return;
    }

    const QByteArray body = reply->readAll();
    SongParseResult result = parseSongs(body);
    if (!result.error.isEmpty()) {
        setStatus(QStringLiteral("Sync failed: %1").arg(result.error));
        return;
    }

    const QString path = cachePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile cache(path);
    const bool saved = cache.open(QIODevice::WriteOnly) && cache.write(body) == body.size() && cache.commit();

    const qsizetype count = result.songs.size();
    setSongs(std::move(result.songs));
    setStatus(QStringLiteral("Synced %1 · %2%3%4")
                  .arg(QLocale().toString(QDateTime::currentDateTime(), QLocale::ShortFormat), songCountText(count),
                       skippedText(result.skipped),
                       saved ? QString() : QStringLiteral(" (could not save for offline use)")));
}

QString SongLibrary::cachePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/library");
}
