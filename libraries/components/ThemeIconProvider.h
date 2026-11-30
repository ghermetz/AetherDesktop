#pragma once

#include <QFileInfo>
#include <QIcon>
#include <QQuickImageProvider>

/**
 * @brief Serves Freedesktop theme icons or absolute icon file paths to QML Image.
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
        const QSize targetSize = requestedSize.isValid() ? requestedSize : QSize(32, 32);
        QIcon icon;
        if (QFileInfo::exists(id)) {
            icon = QIcon(id);
        } else {
            icon = QIcon::fromTheme(id);
        }
        if (icon.isNull()) {
            icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
        }
        const QPixmap pixmap = icon.pixmap(targetSize);
        if (size) {
            *size = pixmap.size();
        }
        return pixmap;
    }
};
