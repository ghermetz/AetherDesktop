#pragma once

#include <QColor>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QQuickImageProvider>

/**
 * @brief Serves Freedesktop theme icons or absolute icon file paths to QML Image.
 *
 * The id is "<icon name or file path>", optionally followed by "#<color>". With a color suffix the
 * icon is flattened to that single color, keeping its alpha mask: a monochrome glyph that follows
 * the UI theme whatever the icon theme's own colors.
 */
class ThemeIconProvider : public QQuickImageProvider
{
public:
    ThemeIconProvider()
        : QQuickImageProvider(QQuickImageProvider::Pixmap)
    {
    }

    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        QString name = id;
        QColor tint;
        const qsizetype hash = id.lastIndexOf(QLatin1Char('#'));
        if (hash > 0) {
            const QColor parsed(QStringLiteral("#") + id.mid(hash + 1));
            if (parsed.isValid()) {
                name = id.left(hash);
                tint = parsed;
            }
        }

        const QSize targetSize = requestedSize.isValid() ? requestedSize : QSize(32, 32);
        QIcon icon;
        // "qrc:/path" is the URL spelling; the resource engine wants the canonical ":/path".
        const bool isResource = name.startsWith(QStringLiteral("qrc:"));
        if (isResource || QFileInfo::exists(name)) {
            icon = QIcon(isResource ? (QLatin1Char(':') + name.mid(4)) : name);
        } else {
            icon = QIcon::fromTheme(name);
        }
        if (icon.isNull()) {
            icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
        }
        QPixmap pixmap = icon.pixmap(targetSize);
        if (tint.isValid() && !pixmap.isNull()) {
            const qreal ratio = pixmap.devicePixelRatio();
            QPixmap flat(pixmap.size());
            flat.setDevicePixelRatio(ratio);
            flat.fill(Qt::transparent);
            QPainter painter(&flat);
            painter.drawPixmap(0, 0, pixmap);
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(QRect(QPoint(0, 0), pixmap.size()), tint);
            painter.end();
            pixmap = flat;
        }
        if (size) {
            *size = pixmap.size();
        }
        return pixmap;
    }
};
