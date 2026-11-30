#pragma once

#include <QByteArray>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusUnixFileDescriptor>
#include <QImage>
#include <QQuickImageProvider>
#include <QThread>
#include <QUrl>
#include <QVariantMap>

#include <fcntl.h>
#include <unistd.h>

/**
 * @brief Captures live KWin Wayland window thumbnails via org.kde.KWin.ScreenShot2.
 */
class WindowThumbnailProvider : public QQuickImageProvider
{
public:
    WindowThumbnailProvider()
        : QQuickImageProvider(QQuickImageProvider::Image, QQmlImageProviderBase::ForceAsynchronousImageLoading)
    {
    }

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        QString uuid = QUrl::fromPercentEncoding(id.section(QLatin1Char('?'), 0, 0).toUtf8()).trimmed();
        if (uuid.isEmpty()) {
            return {};
        }
        if (!uuid.startsWith(QLatin1Char('{'))) {
            uuid = QLatin1Char('{') + uuid + QLatin1Char('}');
        }

        int fds[2];
        if (::pipe2(fds, O_CLOEXEC) != 0) {
            return {};
        }

        QDBusUnixFileDescriptor pipeFd(fds[1]);
        ::close(fds[1]);

        const QString connName = QStringLiteral("aether_winthumb_%1")
            .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()));
        QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, connName);
        if (!bus.isConnected()) {
            ::close(fds[0]);
            QDBusConnection::disconnectFromBus(connName);
            return {};
        }

        QDBusMessage call = QDBusMessage::createMethodCall(
            QStringLiteral("org.kde.KWin"),
            QStringLiteral("/org/kde/KWin/ScreenShot2"),
            QStringLiteral("org.kde.KWin.ScreenShot2"),
            QStringLiteral("CaptureWindow"));
        call << uuid
             << QVariantMap{{QStringLiteral("include-decoration"), true}}
             << QVariant::fromValue(pipeFd);

        const QDBusReply<QVariantMap> reply = bus.call(call, QDBus::Block, 1500);
        pipeFd = QDBusUnixFileDescriptor(); // close sender's dup before reading EOF
        QDBusConnection::disconnectFromBus(connName);

        if (!reply.isValid()) {
            ::close(fds[0]);
            return {};
        }

        const QVariantMap meta = reply.value();
        const int w = meta.value(QStringLiteral("width")).toInt();
        const int h = meta.value(QStringLiteral("height")).toInt();
        const int stride = meta.value(QStringLiteral("stride")).toInt();
        const int fmt = meta.value(QStringLiteral("format")).toInt();

        QByteArray raw;
        if (w > 0 && h > 0 && stride > 0) {
            raw.reserve(stride * h);
        }
        char buf[65536];
        ssize_t n = 0;
        while ((n = ::read(fds[0], buf, sizeof(buf))) > 0) {
            raw.append(buf, static_cast<int>(n));
        }
        ::close(fds[0]);

        if (w <= 0 || h <= 0 || stride <= 0 || raw.size() < stride * h) {
            return {};
        }

        QImage img(reinterpret_cast<const uchar *>(raw.constData()), w, h, stride, static_cast<QImage::Format>(fmt));
        if (img.isNull()) {
            return {};
        }

        const QSize target = (requestedSize.isValid() && !requestedSize.isEmpty())
            ? requestedSize
            : QSize(320, 200);
        QImage scaled = img.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (size) {
            *size = scaled.size();
        }
        return scaled;
    }
};
