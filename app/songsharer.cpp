#include "songsharer.h"

#include "chordsheet.h"
#include "guitar.h"
#include "songlibrary.h"
#include "ukulele.h"

#include <algorithm>

#include <QDesktopServices>
#include <QDir>
#include <QFontMetricsF>
#include <QLocale>
#include <QMap>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

#if defined(Q_OS_ANDROID)
#include <QCoreApplication>
#include <QJniObject>
#elif defined(Q_OS_IOS)
bool shareFileIos(const QString &path);
#endif

namespace {

// Everything below is laid out in points: the writer's resolution is set to 72 dpi, so one
// device unit is one point and font point sizes match.
constexpr qreal kTitleSize = 22;
constexpr qreal kDetailSize = 11;
constexpr qreal kLyricSize = 12;
constexpr qreal kBoxPadding = 8;
// The drawing grid for chord diagrams, the same as ChordDiagram.qml's
constexpr qreal kDiagramWidth = 200;
constexpr qreal kDiagramHeight = 255;

struct PlacedPiece
{
    qreal x;
    QString chord;
    QString text;
};

// One visual row of a lyric line. A long line wraps onto several rows.
struct Row
{
    QList<PlacedPiece> pieces;
    qreal height;
    bool withChords;
};

class PdfLayout
{
public:
    PdfLayout(QPdfWriter &writer, bool hideChords)
        : m_writer(writer)
        , m_hideChords(hideChords)
    {
        m_lyricFont.setPointSizeF(kLyricSize);
        m_chordFont = m_lyricFont;
        m_chordFont.setBold(true);
        m_pageHeight = writer.height();
        m_width = writer.width();
    }

    bool begin() { return m_painter.begin(&m_writer); }
    void end() { m_painter.end(); }

    // Title, then each non-empty detail line (author, capo) in grey, all centred
    void heading(const QString &title, const QStringList &details)
    {
        QFont titleFont = m_lyricFont;
        titleFont.setPointSizeF(kTitleSize);
        titleFont.setBold(true);
        paragraph(title, titleFont, Qt::black);

        QFont detailFont = m_lyricFont;
        detailFont.setPointSizeF(kDetailSize);
        for (const QString &detail : details) {
            if (!detail.isEmpty())
                paragraph(detail, detailFont, Qt::darkGray);
        }
        m_y += 4;
    }

    // A grid of chord diagrams, six to a row, in the order the chords first appear. Spacing is
    // kept tight, since the diagrams have their own margins built in and every line saved helps
    // a song fit on one page.
    // songShapes: the song's own guitar shapes, used first (see Guitar::shape)
    void diagrams(const QStringList &chords, bool ukulele, const QList<QPair<QString, QString>> &songShapes)
    {
        if (chords.isEmpty())
            return;
        constexpr int perRow = 6;
        constexpr qreal gap = 8;
        constexpr qreal rowGap = 0;
        const qreal width = (m_width - gap * (perRow - 1)) / perRow;
        const qreal height = width * kDiagramHeight / kDiagramWidth;

        for (int i = 0; i < chords.size(); ++i) {
            const int column = i % perRow;
            if (column == 0 && i > 0)
                m_y += height + rowGap;
            if (column == 0 && m_y + height > m_pageHeight)
                newPage();
            const QRectF tile(column * (width + gap), m_y, width, height);
            const auto shape = ukulele ? Ukulele::shape(chords[i]) : Guitar::shape(chords[i], songShapes);
            if (shape)
                drawShape(tile, chords[i], *shape);
            else
                drawMissing(tile, chords[i]);
        }
        // The bottom of each diagram is empty below the last fret, so the lyrics can start
        // slightly inside its box
        m_y += height * 0.96 + 6;
    }

    void block(const QVariantMap &block)
    {
        const bool boxed = block.value(QStringLiteral("boxed")).toBool();
        const qreal padding = boxed ? kBoxPadding : 0;
        const QList<Row> rows = layoutRows(block.value(QStringLiteral("lines")).toList(), m_width - 2 * padding);
        if (rows.isEmpty())
            return;

        const qreal lineGap = kLyricSize * 0.5;
        qreal height = 2 * padding;
        for (const Row &row : rows)
            height += row.height + lineGap;
        height -= lineGap;

        // Keep a repeat box on one page when it fits on one
        if (boxed && m_y + height > m_pageHeight && height <= m_pageHeight)
            newPage();

        if (boxed) {
            const qreal visible = std::min(height, m_pageHeight - m_y);
            m_painter.setPen(Qt::NoPen);
            m_painter.setBrush(QColor(0, 0, 0, 20));
            m_painter.drawRoundedRect(QRectF(0, m_y, m_width, visible), 6, 6);

            const QString label = block.value(QStringLiteral("label")).toString();
            if (!label.isEmpty()) {
                m_painter.setFont(m_chordFont);
                m_painter.setPen(Qt::black);
                m_painter.drawText(QRectF(0, m_y + padding, m_width - padding, kLyricSize * 2),
                                   Qt::AlignRight | Qt::AlignTop, label);
            }
        }

        m_y += padding;
        for (const Row &row : rows) {
            if (m_y + row.height > m_pageHeight)
                newPage();
            drawRow(row, padding);
            m_y += row.height + lineGap;
        }
        m_y += padding - lineGap + 10;
    }

private:
    void paragraph(const QString &text, const QFont &font, const QColor &color)
    {
        m_painter.setFont(font);
        m_painter.setPen(color);
        QRectF used;
        m_painter.drawText(QRectF(0, m_y, m_width, m_pageHeight - m_y), Qt::TextWordWrap | Qt::AlignHCenter, text, &used);
        m_y += used.height() + 2;
    }

    QList<Row> layoutRows(const QVariantList &lines, qreal width) const
    {
        const QFontMetricsF lyric(m_lyricFont, &m_writer);
        const QFontMetricsF chord(m_chordFont, &m_writer);
        const qreal space = lyric.horizontalAdvance(u' ');
        const qreal chordGap = space * 0.6;

        QList<Row> rows;
        for (const QVariant &lineValue : lines) {
            const QVariantMap line = lineValue.toMap();
            if (m_hideChords && line.value(QStringLiteral("chordOnly")).toBool())
                continue;
            const bool withChords = line.value(QStringLiteral("hasChords")).toBool() && !m_hideChords;
            const QVariantList words = line.value(QStringLiteral("words")).toList();
            // A line of only chords (a progression row, an intro) has no lyric row under it
            const bool withText = std::any_of(words.cbegin(), words.cend(), [](const QVariant &word) {
                const QVariantList pieces = word.toList();
                return std::any_of(pieces.cbegin(), pieces.cend(), [](const QVariant &piece) {
                    return !piece.toMap().value(QStringLiteral("text")).toString().trimmed().isEmpty();
                });
            });
            const qreal rowHeight = (withText || !withChords ? lyric.height() : 0) + (withChords ? chord.height() : 0);

            Row row{{}, rowHeight, withChords};
            qreal x = 0;
            for (const QVariant &wordValue : words) {
                // A piece is as wide as the wider of its chord and its text, as on screen
                QList<PlacedPiece> pieces;
                qreal wordWidth = 0;
                for (const QVariant &pieceValue : wordValue.toList()) {
                    const QVariantMap piece = pieceValue.toMap();
                    const QString chordText = withChords ? piece.value(QStringLiteral("chord")).toString() : QString();
                    const QString text = piece.value(QStringLiteral("text")).toString();
                    const qreal chordWidth = chordText.isEmpty() ? 0 : chord.horizontalAdvance(chordText) + chordGap;
                    pieces.append({wordWidth, chordText, text});
                    wordWidth += std::max(lyric.horizontalAdvance(text), chordWidth);
                }
                if (x > 0 && x + wordWidth > width) {
                    rows.append(row);
                    row = Row{{}, rowHeight, withChords};
                    x = 0;
                }
                for (PlacedPiece &piece : pieces) {
                    piece.x += x;
                    row.pieces.append(piece);
                }
                x += wordWidth + space;
            }
            rows.append(row);
        }
        return rows;
    }

    void drawRow(const Row &row, qreal indent)
    {
        const QFontMetricsF chord(m_chordFont, &m_writer);
        const QFontMetricsF lyric(m_lyricFont, &m_writer);
        const qreal textTop = m_y + (row.withChords ? chord.height() : 0);
        m_painter.setPen(Qt::black);
        for (const PlacedPiece &piece : row.pieces) {
            if (!piece.chord.isEmpty()) {
                m_painter.setFont(m_chordFont);
                m_painter.drawText(QPointF(indent + piece.x, m_y + chord.ascent()), piece.chord);
            }
            m_painter.setFont(m_lyricFont);
            m_painter.drawText(QPointF(indent + piece.x, textTop + lyric.ascent()), piece.text);
        }
    }

    // No diagram for this chord: a grey tile with its name, as in the app
    void drawMissing(const QRectF &tile, const QString &chord)
    {
        m_painter.setPen(Qt::NoPen);
        m_painter.setBrush(QColor(0, 0, 0, 20));
        m_painter.drawRoundedRect(tile, 6, 6);
        m_painter.setPen(Qt::black);
        m_painter.setFont(m_chordFont);
        m_painter.drawText(tile.adjusted(0, 0, 0, -10), Qt::AlignCenter, chord);
        QFont small = m_lyricFont;
        small.setPointSizeF(7);
        m_painter.setFont(small);
        m_painter.setPen(Qt::darkGray);
        m_painter.drawText(tile.adjusted(0, 14, 0, 0), Qt::AlignCenter, QStringLiteral("no diagram"));
    }

    // Same drawing as ChordDiagram.qml: on a 200×255 grid, scaled into the tile
    void drawShape(const QRectF &tile, const QString &name, const ChordShape &shape)
    {
        constexpr qreal left = 40, right = 160, top = 92, bottom = 240;
        const DiagramWindow window = ChordShapes::window(shape);
        const int fretCount = window.fretCount;
        const int strings = static_cast<int>(shape.frets.size());
        const qreal stringGap = (right - left) / (strings - 1);
        // Smaller than the string spacing, so dots on neighbouring strings don't touch
        const qreal dot = std::min<qreal>(26, stringGap - 3);
        const qreal fretGap = (bottom - top) / fretCount;
        const auto stringX = [&](int string) { return left + string * stringGap; };
        const auto fretY = [&](int fret) { return top + (fret - window.baseFret + 0.5) * fretGap; };
        const auto finger = [&](int string) { return string < shape.fingers.size() ? shape.fingers[string] : 0; };

        m_painter.save();
        m_painter.translate(tile.topLeft());
        m_painter.scale(tile.width() / kDiagramWidth, tile.height() / kDiagramHeight);

        QFont nameFont = m_lyricFont;
        nameFont.setPointSizeF(26);
        m_painter.setFont(nameFont);
        m_painter.setPen(Qt::black);
        m_painter.drawText(QRectF(0, 4, kDiagramWidth, 44), Qt::AlignHCenter | Qt::AlignTop, name);

        m_painter.setPen(QPen(Qt::black, 2));
        m_painter.setBrush(Qt::NoBrush);
        for (int i = 0; i < strings; ++i) {
            const QPointF marker(stringX(i), 65);
            if (shape.frets[i] == 0) {
                m_painter.drawEllipse(marker, 8, 8);
            } else if (shape.frets[i] < 0) {
                m_painter.drawLine(marker + QPointF(-7, -7), marker + QPointF(7, 7));
                m_painter.drawLine(marker + QPointF(-7, 7), marker + QPointF(7, -7));
            }
        }

        m_painter.setPen(Qt::NoPen);
        m_painter.setBrush(Qt::black);
        // A thick nut when the diagram starts at the nut; otherwise a plain top line and the
        // starting fret beside it
        if (window.baseFret == 1)
            m_painter.drawRect(QRectF(left - 1, top - 6, right - left + 2, 7));
        else
            m_painter.drawRect(QRectF(left, top - 1, right - left, 2));
        for (int i = 0; i < strings; ++i)
            m_painter.drawRect(QRectF(stringX(i) - 1, top, 2, bottom - top));
        for (int fret = 1; fret <= fretCount; ++fret)
            m_painter.drawRect(QRectF(left, top + fret * fretGap - 1, right - left, 2));

        QFont fingerFont = m_lyricFont;
        fingerFont.setPointSizeF(15);
        if (window.baseFret > 1) {
            // Clear of a dot or barre end on the last string
            QFont labelFont = m_lyricFont;
            labelFont.setPointSizeF(13);
            m_painter.setFont(labelFont);
            m_painter.setPen(Qt::black);
            const qreal labelX = right + dot / 2 + 3;
            m_painter.drawText(QRectF(labelX, top, kDiagramWidth + 10 - labelX, fretGap), Qt::AlignLeft | Qt::AlignVCenter,
                               QStringLiteral("%1fr").arg(window.baseFret));
        }

        // A finger on the same fret across several strings is a barre: one bar from the first
        // to the last of those strings
        struct Span { int first; int last; };
        QMap<QPair<int, int>, Span> spans;
        for (int i = 0; i < strings; ++i) {
            if (finger(i) <= 0 || shape.frets[i] <= 0)
                continue;
            const QPair<int, int> key(finger(i), shape.frets[i]);
            if (spans.contains(key))
                spans[key].last = i;
            else
                spans.insert(key, {i, i});
        }

        m_painter.setFont(fingerFont);
        for (auto it = spans.constBegin(); it != spans.constEnd(); ++it) {
            const qreal x1 = stringX(it->first) - dot / 2;
            const qreal x2 = stringX(it->last) + dot / 2;
            const QRectF shapeRect(x1, fretY(it.key().second) - dot / 2, x2 - x1, dot);
            m_painter.setPen(Qt::NoPen);
            m_painter.setBrush(Qt::black);
            m_painter.drawRoundedRect(shapeRect, dot / 2, dot / 2);
            m_painter.setPen(Qt::white);
            m_painter.drawText(shapeRect, Qt::AlignCenter, QString::number(it.key().first));
        }
        // Strings with a fret but no finger number get a plain dot
        for (int i = 0; i < strings; ++i) {
            if (shape.frets[i] <= 0 || finger(i) > 0)
                continue;
            m_painter.setPen(Qt::NoPen);
            m_painter.setBrush(Qt::black);
            m_painter.drawEllipse(QPointF(stringX(i), fretY(shape.frets[i])), dot / 2, dot / 2);
        }

        m_painter.restore();
    }

    void newPage()
    {
        m_writer.newPage();
        m_y = 0;
    }

    QPdfWriter &m_writer;
    QPainter m_painter;
    bool m_hideChords;
    QFont m_lyricFont;
    QFont m_chordFont;
    qreal m_width = 0;
    qreal m_pageHeight = 0;
    qreal m_y = 0;
};

// The capo line: only shown when there's a capo to put on, and not at all for lyrics only,
// where the capo means nothing to the reader
QString capoText(int capo, bool hideChords)
{
    if (hideChords || capo == 0)
        return {};
    return QStringLiteral("Capo %1").arg(capo);
}

// A file name the share sheet will show to the recipient, so keep the title readable and
// only drop characters that aren't allowed in file names
QString fileNameFor(const QString &title)
{
    static const QRegularExpression unsafe(QStringLiteral("[/\\\\:*?\"<>|]"));
    QString name = QString(title).replace(unsafe, QStringLiteral(" ")).simplified();
    return name.isEmpty() ? QStringLiteral("Song") : name;
}

}

SongSharer::SongSharer(QObject *parent)
    : QObject(parent)
{
}

bool SongSharer::share(const QVariantMap &song, int semitones, int capo, bool hideChords, const QString &instrument, bool diagrams)
{
    const QString path = writePdf(song, semitones, capo, hideChords, instrument, diagrams);
    if (path.isEmpty())
        return false;
    return shareFile(path, song.value(QStringLiteral("title")).toString());
}

QString SongSharer::writePdf(const QVariantMap &song, int semitones, int capo, bool hideChords, const QString &instrument, bool diagrams)
{
    // One folder per share, emptied each time, so old PDFs don't pile up in app storage.
    // On Android it must be inside the app's files directory, which Qt's default
    // FileProvider (authority <package>.qtprovider) is set up to share.
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/shared"));
    dir.removeRecursively();
    if (!QDir().mkpath(dir.path()))
        return {};

    const QString title = song.value(QStringLiteral("title")).toString();
    const QString path = dir.filePath(fileNameFor(title) + QStringLiteral(".pdf"));

    QPdfWriter writer(path);
    writer.setResolution(72);
    writer.setPageSize(QLocale().measurementSystem() == QLocale::ImperialUSSystem ? QPageSize(QPageSize::Letter)
                                                                                 : QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(18, 16, 18, 14), QPageLayout::Millimeter);
    writer.setTitle(title);
    writer.setCreator(QStringLiteral("Songbook"));

    PdfLayout layout(writer, hideChords);
    if (!layout.begin())
        return {};

    const QString lyrics = song.value(QStringLiteral("lyrics")).toString();
    const QString progression = ChordSheet::progressionLine(song.value(QStringLiteral("progression")).toString());
    layout.heading(title, {song.value(QStringLiteral("author")).toString(),
                           capoText(capo, hideChords)});
    if (!hideChords) {
        if (diagrams) {
            // The song's own fingerings are for the song as written, so not once it's shifted
            const auto songShapes = semitones == 0
                ? SongLibrary::songShapeList(song.value(QStringLiteral("fretShapes")).toMap())
                : QList<QPair<QString, QString>>();
            layout.diagrams(ChordSheet::chordsUsed(progression + u'\n' + lyrics, semitones),
                            instrument == QStringLiteral("ukulele"), songShapes);
        }
        for (const QVariant &block : ChordSheet::layout(progression, semitones))
            layout.block(block.toMap());
    }

    const QVariantList blocks = ChordSheet::layout(lyrics, semitones);
    for (const QVariant &block : blocks)
        layout.block(block.toMap());
    layout.end();
    return path;
}

bool SongSharer::shareFile(const QString &path, const QString &title)
{
#if defined(Q_OS_ANDROID)
    // Intent.ACTION_SEND with a content:// URI from Qt's FileProvider, wrapped in a chooser
    // so the user picks the app to send with.
    QJniObject context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid())
        return false;
    const QString authority = context.callMethod<jstring>("getPackageName").toString() + QStringLiteral(".qtprovider");
    QJniObject file("java/io/File", QJniObject::fromString(path).object<jstring>());
    QJniObject uri = QJniObject::callStaticMethod<jobject>(
        "androidx/core/content/FileProvider", "getUriForFile",
        "(Landroid/content/Context;Ljava/lang/String;Ljava/io/File;)Landroid/net/Uri;", context.object(),
        QJniObject::fromString(authority).object<jstring>(), file.object());
    if (!uri.isValid())
        return false;

    constexpr jint grantReadUriPermission = 0x00000001;
    constexpr jint newTask = 0x10000000;
    QJniObject intent("android/content/Intent", QJniObject::fromString(QStringLiteral("android.intent.action.SEND")).object<jstring>());
    intent.callObjectMethod("setType", "(Ljava/lang/String;)Landroid/content/Intent;",
                            QJniObject::fromString(QStringLiteral("application/pdf")).object<jstring>());
    intent.callObjectMethod("putExtra", "(Ljava/lang/String;Landroid/os/Parcelable;)Landroid/content/Intent;",
                            QJniObject::fromString(QStringLiteral("android.intent.extra.STREAM")).object<jstring>(),
                            uri.object());
    intent.callObjectMethod("putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
                            QJniObject::fromString(QStringLiteral("android.intent.extra.SUBJECT")).object<jstring>(),
                            QJniObject::fromString(title).object<jstring>());
    // ClipData carries the read permission through the chooser to the app the user picks
    QJniObject clip = QJniObject::callStaticMethod<jobject>(
        "android/content/ClipData", "newRawUri", "(Ljava/lang/CharSequence;Landroid/net/Uri;)Landroid/content/ClipData;",
        QJniObject::fromString(title).object<jstring>(), uri.object());
    intent.callMethod<void>("setClipData", "(Landroid/content/ClipData;)V", clip.object());
    intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", grantReadUriPermission);

    QJniObject chooser = QJniObject::callStaticMethod<jobject>(
        "android/content/Intent", "createChooser",
        "(Landroid/content/Intent;Ljava/lang/CharSequence;)Landroid/content/Intent;", intent.object(),
        QJniObject::fromString(title).object<jstring>());
    chooser.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", grantReadUriPermission | newTask);
    context.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", chooser.object());
    return true;
#elif defined(Q_OS_IOS)
    Q_UNUSED(title);
    return shareFileIos(path);
#else
    // No share sheet on desktop: open the PDF instead, which is also how it's checked during
    // development
    Q_UNUSED(title);
    return QDesktopServices::openUrl(QUrl::fromLocalFile(path));
#endif
}
