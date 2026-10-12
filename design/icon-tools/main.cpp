#include <QGuiApplication>
#include <QSvgRenderer>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QDir>
#include <QCollator>
#include <algorithm>
// Renders the icon SVGs with Qt's SVG renderer.
//   iconrender <dir>                          every .svg in dir -> <name>.png (1024 px), plus
//                                             contact-sheet.png comparing them
//   iconrender <svg> <png> <size> [opaque]    one file at the given size; "opaque" drops the
//                                             alpha channel (the App Store requires that)
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    if (argc >= 4) {
        QSvgRenderer r(QString::fromLocal8Bit(argv[1]));
        const int size = QString(argv[3]).toInt();
        const bool opaque = argc >= 5 && QString(argv[4]) == "opaque";
        QImage img(size, size, opaque ? QImage::Format_RGB32 : QImage::Format_ARGB32);
        img.fill(opaque ? Qt::white : Qt::transparent);
        { QPainter p(&img); p.setRenderHint(QPainter::Antialiasing); r.render(&p); }
        return img.save(QString::fromLocal8Bit(argv[2])) ? 0 : 1;
    }
    QDir dir(argv[1]);
    QStringList files = dir.entryList({"*.svg"}, QDir::Files);
    QCollator collator; collator.setNumericMode(true);
    std::sort(files.begin(), files.end(), [&](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });
    const int cell = 300, small = 90, pad = 30, labelH = 40;
    const int cols = 4, rows = (files.size() + cols - 1) / cols;
    QImage sheet(cols * (cell + pad) + pad, rows * (cell + small + labelH + 3 * pad) + pad, QImage::Format_ARGB32);
    sheet.fill(QColor("#e9e9ee"));
    QPainter sp(&sheet);
    sp.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < files.size(); ++i) {
        QSvgRenderer r(dir.filePath(files[i]));
        QImage img(1024, 1024, QImage::Format_ARGB32);
        img.fill(Qt::transparent);
        { QPainter p(&img); p.setRenderHint(QPainter::Antialiasing); r.render(&p); }
        img.save(dir.filePath(QFileInfo(files[i]).baseName() + ".png"));
        const int x = pad + (i % cols) * (cell + pad), y = pad + (i / cols) * (cell + small + labelH + 3 * pad);
        // iOS-style rounded square (corner ~22.5% of size)
        QPainterPath clip; clip.addRoundedRect(QRectF(x, y, cell, cell), cell * 0.225, cell * 0.225);
        sp.save(); sp.setClipPath(clip); sp.drawImage(QRectF(x, y, cell, cell), img); sp.restore();
        QPainterPath clip2; QRectF sr(x + (cell - small) / 2.0, y + cell + pad, small, small);
        clip2.addRoundedRect(sr, small * 0.225, small * 0.225);
        sp.save(); sp.setClipPath(clip2); sp.drawImage(sr, img.scaled(small * 2, small * 2, Qt::KeepAspectRatio, Qt::SmoothTransformation)); sp.restore();
        QFont f; f.setPixelSize(20); sp.setFont(f); sp.setPen(Qt::black);
        sp.drawText(QRectF(x, y + cell + small + 1.5 * pad, cell, labelH), Qt::AlignHCenter, QFileInfo(files[i]).baseName());
    }
    sp.end();
    sheet.save(dir.filePath("contact-sheet.png"));
}
