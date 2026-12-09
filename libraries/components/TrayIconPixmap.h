#pragma once

#include <QByteArray>
#include <QDBusArgument>
#include <QImage>

// Largest edge accepted for a tray icon sent by another program (a 1024 px ARGB32 image is 4 MiB of raw pixels).
inline constexpr int maxTrayIconEdge = 1024;

/**
 * @brief Whether an "IconPixmap" entry of an org.kde.StatusNotifierItem can be a 32-bit pixel buffer.
 *
 * The three numbers come from another process and may describe far more pixels than they carry bytes:
 * the byte count is therefore compared in 64 bits, where no multiplication can wrap.
 */
inline bool isPlausibleTrayIcon(int width, int height, qsizetype byteCount)
{
    if (width <= 0 || height <= 0 || width > maxTrayIconEdge || height > maxTrayIconEdge) {
        return false;
    }
    return byteCount >= qsizetype(width) * height * 4;
}

/**
 * @brief Converts ARGB32 pixels in network byte order (A, R, G, B) into an image that owns its pixels.
 *
 * Returns a null image for anything isPlausibleTrayIcon() rejects.
 */
inline QImage trayIconImage(int width, int height, const QByteArray &argb)
{
    if (!isPlausibleTrayIcon(width, height, argb.size())) {
        return {};
    }

    const qsizetype pixelCount = qsizetype(width) * height;
    QByteArray rgba(pixelCount * 4, Qt::Uninitialized);
    const uchar *src = reinterpret_cast<const uchar *>(argb.constData());
    uchar *dst = reinterpret_cast<uchar *>(rgba.data());
    for (qsizetype i = 0; i < pixelCount; ++i) {
        dst[i * 4 + 0] = src[i * 4 + 1];
        dst[i * 4 + 1] = src[i * 4 + 2];
        dst[i * 4 + 2] = src[i * 4 + 3];
        dst[i * 4 + 3] = src[i * 4 + 0];
    }
    const QImage view(reinterpret_cast<const uchar *>(rgba.constData()), width, height,
                      QImage::Format_RGBA8888);
    return view.copy();
}

/**
 * @brief Decodes the "IconPixmap" property of an org.kde.StatusNotifierItem.
 *
 * The value is an array of (width, height, bytes) entries. The widest plausible entry wins;
 * the result is a null image when there is none.
 */
inline QImage decodeTrayIconPixmap(const QDBusArgument &pixmap)
{
    if (pixmap.currentType() != QDBusArgument::ArrayType) {
        return {};
    }

    int bestWidth = 0;
    int bestHeight = 0;
    QByteArray bestBytes;

    pixmap.beginArray();
    while (!pixmap.atEnd()) {
        int width = 0;
        int height = 0;
        QByteArray bytes;
        pixmap.beginStructure();
        pixmap >> width >> height >> bytes;
        pixmap.endStructure();
        if (width > bestWidth && isPlausibleTrayIcon(width, height, bytes.size())) {
            bestWidth = width;
            bestHeight = height;
            bestBytes = bytes;
        }
    }
    pixmap.endArray();

    return trayIconImage(bestWidth, bestHeight, bestBytes);
}

/**
 * @brief Extracts the human-readable title from an org.kde.StatusNotifierItem ToolTip property.
 *
 * The D-Bus signature is (sa(iiay)ss): iconName, iconPixmap array, title, description.
 */
inline QString extractTrayToolTipTitle(const QVariant &prop)
{
    if (!prop.canConvert<QDBusArgument>()) {
        return {};
    }
    const QDBusArgument arg = prop.value<QDBusArgument>();
    if (arg.currentType() != QDBusArgument::StructureType) {
        return {};
    }
    QString iconName;
    QString title;
    QString description;
    arg.beginStructure();
    arg >> iconName;
    if (!arg.atEnd()) {
        arg.beginArray();
        while (!arg.atEnd()) {
            int w = 0;
            int h = 0;
            QByteArray bytes;
            arg.beginStructure();
            arg >> w >> h >> bytes;
            arg.endStructure();
        }
        arg.endArray();
    }
    if (!arg.atEnd()) {
        arg >> title;
    }
    if (!arg.atEnd()) {
        arg >> description;
    }
    arg.endStructure();
    return title.trimmed();
}
