#include <QImage>
#include <QTest>

#include "PinnedAppMatch.h"
#include "TrayIconPixmap.h"

class TestComponents : public QObject
{
    Q_OBJECT

    // Four ARGB32 pixels (0xAARRGGBB), laid out in network byte order (A, R, G, B) as the protocol carries them:
    // opaque red, half-transparent green, opaque blue, fully transparent grey.
    static QByteArray argbQuads()
    {
        const QRgb pixels[4] = {0xFFFF0000, 0x8000FF00, 0xFF0000FF, 0x00123456};
        QByteArray bytes;
        for (const QRgb pixel : pixels) {
            bytes.append(char((pixel >> 24) & 0xFF));
            bytes.append(char((pixel >> 16) & 0xFF));
            bytes.append(char((pixel >> 8) & 0xFF));
            bytes.append(char(pixel & 0xFF));
        }
        return bytes;
    }

private Q_SLOTS:
    void testTrayIconSizeIsCheckedWhereItCannotWrap()
    {
        // Sizes that can be a 32-bit pixel buffer.
        QVERIFY(isPlausibleTrayIcon(16, 16, 1024));
        QVERIFY(isPlausibleTrayIcon(16, 16, 2048));
        QVERIFY(isPlausibleTrayIcon(maxTrayIconEdge, maxTrayIconEdge, qsizetype(maxTrayIconEdge) * maxTrayIconEdge * 4));

        // Declared sizes whose product wraps around in 32 bits.
        QVERIFY(!isPlausibleTrayIcon(32768, 32768, 4));
        QVERIFY(!isPlausibleTrayIcon(32769, 32768, 131072));
        QVERIFY(!isPlausibleTrayIcon(65536, 65536, 1));

        // Other impossible descriptions.
        QVERIFY(!isPlausibleTrayIcon(0, 16, 1024));
        QVERIFY(!isPlausibleTrayIcon(16, 0, 1024));
        QVERIFY(!isPlausibleTrayIcon(-16, 16, 1024));
        QVERIFY(!isPlausibleTrayIcon(16, -1, 1024));
        QVERIFY(!isPlausibleTrayIcon(16, 16, 1023));
        QVERIFY(!isPlausibleTrayIcon(maxTrayIconEdge + 1, 1, qsizetype(maxTrayIconEdge + 1) * 4));
    }

    void testTrayIconImageReadsNetworkByteOrder()
    {
        const QImage image = trayIconImage(2, 2, argbQuads());

        QVERIFY(!image.isNull());
        QCOMPARE(image.size(), QSize(2, 2));
        QVERIFY(image.format() == QImage::Format_RGBA8888);
        QCOMPARE(image.pixelColor(0, 0).rgba(), QRgb(0xFFFF0000));
        QCOMPARE(image.pixelColor(1, 0).rgba(), QRgb(0x8000FF00));
        QCOMPARE(image.pixelColor(0, 1).rgba(), QRgb(0xFF0000FF));
        QCOMPARE(image.pixelColor(1, 1).rgba(), QRgb(0x00123456));
    }

    void testTrayIconImageRefusesUncheckedBuffers()
    {
        QVERIFY(trayIconImage(32768, 32768, QByteArray(4, 'x')).isNull());
        QVERIFY(trayIconImage(16, 16, QByteArray(1023, 'x')).isNull());
        QVERIFY(trayIconImage(16, 16, QByteArray()).isNull());
        QVERIFY(trayIconImage(0, 0, QByteArray()).isNull());
    }

    // An entry pinned from a running window carries the window's application id, without ".desktop":
    // only that suffix is removed from an identifier.
    void testPinnedEntryKeepsItsWholeIdentifier()
    {
        QCOMPARE(pinnedAppKey(QStringLiteral("org.kde.konsole")), QStringLiteral("org.kde.konsole"));
        QCOMPARE(pinnedAppKey(QStringLiteral("Steam.desktop")), QStringLiteral("steam"));
        QCOMPARE(pinnedAppKey(QStringLiteral("aether-settings.desktop")), QStringLiteral("aether-settings"));
    }

    void testWindowBelongsToItsPinnedEntryOnly()
    {
        // Discover hid under a Konsole pinned from a running window: the identifier was cut down to "org.kde".
        QVERIFY(!windowBelongsToPinnedApp(QStringLiteral("org.kde.discover"), QStringLiteral("org.kde.konsole"),
                                          {QStringLiteral("org.kde.konsole")}));
        QVERIFY(windowBelongsToPinnedApp(QStringLiteral("org.kde.konsole"), QStringLiteral("org.kde.konsole"),
                                         {QStringLiteral("org.kde.konsole")}));

        // Entry of an application: its identifier, with or without the suffix, or the name of a command.
        QVERIFY(windowBelongsToPinnedApp(QStringLiteral("org.kde.konsole"), QStringLiteral("org.kde.konsole.desktop"), {}));
        QVERIFY(windowBelongsToPinnedApp(QStringLiteral("org.kde.kwrite"), QStringLiteral("org.kde.kwrite.desktop"), {}));
        QVERIFY(windowBelongsToPinnedApp(QStringLiteral("pcmanfm-qt"), QStringLiteral("pcmanfm-qt.desktop"),
                                         {QStringLiteral("aether-files"), QStringLiteral("pcmanfm-qt"), QStringLiteral("nemo")}));
        QVERIFY(windowBelongsToPinnedApp(QStringLiteral("app.zen_browser.zen"), QStringLiteral("app.zen_browser.zen.desktop"),
                                         {QStringLiteral("/usr/bin/flatpak")}));

        // A short command reaches an application id that adds reversed-domain prefixes.
        QVERIFY(windowBelongsToPinnedApp(QStringLiteral("app.zen_browser.zen"), QStringLiteral("zen.desktop"),
                                         {QStringLiteral("zen")}));
        QVERIFY(windowBelongsToPinnedApp(QStringLiteral("org.kde.dolphin"), QString(),
                                         {QStringLiteral("/usr/bin/dolphin")}));

        // A name that merely contains the other belongs to another application.
        QVERIFY(!windowBelongsToPinnedApp(QStringLiteral("steamwebhelper"), QStringLiteral("steam.desktop"), {}));
        QVERIFY(!windowBelongsToPinnedApp(QStringLiteral("kde"), QStringLiteral("org.kde.konsole"), {}));
        QVERIFY(!windowBelongsToPinnedApp(QStringLiteral("org.kde.konsole"), QStringLiteral("org.kde"), {}));

        // Never for the Flatpak launcher itself, nor without an application id.
        QVERIFY(!windowBelongsToPinnedApp(QStringLiteral("flatpak"), QStringLiteral("app.zen_browser.zen.desktop"),
                                          {QStringLiteral("/usr/bin/flatpak")}));
        QVERIFY(!windowBelongsToPinnedApp(QString(), QStringLiteral("org.kde.konsole"), {QStringLiteral("konsole")}));
    }
};

QTEST_GUILESS_MAIN(TestComponents)

#include "tst_components.moc"
