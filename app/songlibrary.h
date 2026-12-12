#pragma once

#include "song.h"

#include <QAbstractListModel>
#include <QNetworkAccessManager>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class QNetworkReply;

class SongLibrary : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    // Multi-select: a song matches if its value is any of the selected ones. An empty list
    // means no filtering on that field. Different fields combine with AND.
    Q_PROPERTY(QStringList typeFilters READ typeFilters NOTIFY typeFiltersChanged)
    Q_PROPERTY(QStringList authorFilters READ authorFilters NOTIFY authorFiltersChanged)
    Q_PROPERTY(QString originFilter READ originFilter WRITE setOriginFilter NOTIFY originFilterChanged)
    Q_PROPERTY(QString subFilter READ subFilter WRITE setSubFilter NOTIFY subFilterChanged)
    Q_PROPERTY(int activeFilterCount READ activeFilterCount NOTIFY activeFilterCountChanged)
    Q_PROPERTY(bool randomActive READ randomActive NOTIFY randomActiveChanged)
    Q_PROPERTY(QStringList typeOptions READ typeOptions NOTIFY songsChanged)
    Q_PROPERTY(QStringList authorOptions READ authorOptions NOTIFY songsChanged)
    Q_PROPERTY(QStringList originOptions READ originOptions NOTIFY songsChanged)
    Q_PROPERTY(QStringList subOptions READ subOptions NOTIFY subOptionsChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool syncing READ syncing NOTIFY syncingChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
    enum Role {
        TitleRole = Qt::UserRole + 1,
        OriginRole,
        AuthorRole,
        TypeRole,
        SnippetRole,
    };

    explicit SongLibrary(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchText() const { return m_searchText; }
    void setSearchText(const QString &text);
    QStringList typeFilters() const { return m_typeFilters; }
    QStringList authorFilters() const { return m_authorFilters; }
    QString originFilter() const { return m_originFilter; }
    void setOriginFilter(const QString &origin);
    QString subFilter() const { return m_subFilter; }
    void setSubFilter(const QString &sub);
    int activeFilterCount() const;
    bool randomActive() const { return m_randomIndex >= 0; }
    QStringList typeOptions() const;
    QStringList authorOptions() const;
    QStringList originOptions() const;
    QStringList subOptions() const;
    int count() const { return static_cast<int>(m_visible.size()); }
    bool syncing() const { return m_reply != nullptr; }
    QString status() const { return m_status; }

    Q_INVOKABLE QVariantMap song(int row) const;
    Q_INVOKABLE void pickRandom();
    Q_INVOKABLE void clearRandom();
    Q_INVOKABLE void toggleType(const QString &type);
    Q_INVOKABLE void toggleAuthor(const QString &author);
    Q_INVOKABLE void clearFilters();
    Q_INVOKABLE void sync();

    Q_INVOKABLE QVariantList sheet(const QString &lyrics, int semitones) const;
    Q_INVOKABLE QStringList chordsUsed(const QString &lyrics, int semitones) const;
    Q_INVOKABLE QString progressionLine(const QString &progression) const;
    // { frets: [...], fingers: [...], baseFret, fretCount } for drawing a guitar diagram
    // (see ChordDiagram.qml), or an empty map if the chord has no guitar shape. songShapes is
    // the song's "fretShapes", used first; pass an empty map once the song is transposed,
    // since its own fingerings no longer apply. See Guitar::shape.
    Q_INVOKABLE QVariantMap guitarShape(const QString &chord, const QVariantMap &songShapes) const;
    // See ChordSheet::simplifiedChord
    Q_INVOKABLE QString simplifiedChord(const QString &chord) const;
    // As guitarShape, for a ukulele. See Ukulele::shape.
    Q_INVOKABLE QVariantMap ukuleleShape(const QString &chord) const;

    // A song's own guitar shapes (Song::shapes) as the "fretShapes" map in song(), chord to
    // frets, and back
    static QVariantMap fretShapes(const QList<QPair<QString, QString>> &shapes);
    static QList<QPair<QString, QString>> songShapeList(const QVariantMap &fretShapes);

signals:
    void searchTextChanged();
    void typeFiltersChanged();
    void authorFiltersChanged();
    void originFilterChanged();
    void subFilterChanged();
    void activeFilterCountChanged();
    void randomActiveChanged();
    void songsChanged();
    void subOptionsChanged();
    void countChanged();
    void syncingChanged();
    void statusChanged();

private:
    struct SearchKeys
    {
        QString title;
        QString lyrics;
    };

    void loadInitialSongs();
    void setSongs(QList<Song> songs);
    QList<int> matchingSongs(QStringList *snippets = nullptr) const;
    bool passesFilters(const Song &song) const;
    void filtersChanged();
    void stopRandom();
    void rebuildVisible();
    void setStatus(const QString &status);
    void onSyncFinished();

    static QString cachePath();

    QList<Song> m_songs;
    QList<SearchKeys> m_searchKeys;
    QList<int> m_visible;
    QStringList m_snippets;
    QString m_searchText;
    QStringList m_typeFilters;
    QStringList m_authorFilters;
    QString m_originFilter;
    QString m_subFilter;
    int m_randomIndex = -1;
    QString m_status;
    QNetworkAccessManager m_network;
    QNetworkReply *m_reply = nullptr;
};
