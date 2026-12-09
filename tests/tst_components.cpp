#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>
#include <QTextStream>

#include "AppIdentity.h"
#include "DesktopEntryLocale.h"
#include "DesktopItemsModel.h"
#include "DesktopSettingsConfig.h"
#include "LauncherPlacement.h"
#include "NetworkConfig.h"
#include "PinnedAppMatch.h"
#include "SystemEventMonitor.h"
#include "SystemTrayBackend.h"
#include "TrayIconPixmap.h"
#include "XkbRegistry.h"

class TestComponents : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // The localized names asserted below depend on the session language.
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }

    void testDesktopEntryLocaleRank()
    {
        QCOMPARE(desktopEntryLocaleRank(QStringLiteral("Name[fr_FR]"), QStringLiteral("Name")), 2);
        QCOMPARE(desktopEntryLocaleRank(QStringLiteral("Name[fr]"), QStringLiteral("Name")), 1);
        QCOMPARE(desktopEntryLocaleRank(QStringLiteral("Name[de]"), QStringLiteral("Name")), 0);
        QCOMPARE(desktopEntryLocaleRank(QStringLiteral("Name"), QStringLiteral("Name")), 0);
        QCOMPARE(desktopEntryLocaleRank(QStringLiteral("GenericName[fr]"), QStringLiteral("Name")), 0);
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        QCOMPARE(desktopEntryLocaleRank(QStringLiteral("Name[fr]"), QStringLiteral("Name")), 0);
        QCOMPARE(desktopEntryLocaleRank(QStringLiteral("Name[de]"), QStringLiteral("Name")), 1);
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }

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

    void testAppIdentityResolvesDesktopAndWmClass()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());

        {
            QFile f(tmp.filePath(QStringLiteral("com.heroicgameslauncher.hgl.desktop")));
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            QTextStream out(&f);
            out << "[Desktop Entry]\n"
                << "Type=Application\n"
                << "Name=Heroic Games Launcher\n"
                << "Name[fr]=Lanceur Heroic\n"
                << "Icon=com.heroicgameslauncher.hgl\n"
                << "StartupWMClass=heroic\n";
        }

        AppIdentityIndex index({tmp.path()});
        const AppIdentity byId = index.lookup(QStringLiteral("com.heroicgameslauncher.hgl"));
        QCOMPARE(byId.name, QStringLiteral("Lanceur Heroic"));
        QCOMPARE(byId.iconName, QStringLiteral("com.heroicgameslauncher.hgl"));

        const AppIdentity byWmClass = index.lookup(QStringLiteral("heroic"));
        QCOMPARE(byWmClass.desktopId, QStringLiteral("com.heroicgameslauncher.hgl.desktop"));
        QCOMPARE(byWmClass.name, QStringLiteral("Lanceur Heroic"));
    }

    void testStartMenuOpensNextToTheDockInItsCurrentMode()
    {
        // Full-width bar: from the bar's left end, clear of the bar (6 + 56 + 6).
        LauncherPlacement bar = launcherPlacementFor(true, QStringLiteral("bottom"), 56, 12);
        QVERIFY(!bar.atTop);
        QVERIFY(!bar.centeredHoriz);
        QCOMPARE(bar.verticalMargin, 68);
        QCOMPARE(bar.leftMargin, 12);

        // Pill: centered on the screen, clear of the taller pill (6 + 64 + 6).
        LauncherPlacement pill = launcherPlacementFor(false, QStringLiteral("bottom"), 56, 12);
        QVERIFY(pill.centeredHoriz);
        QCOMPARE(pill.verticalMargin, 76);
        QCOMPARE(pill.leftMargin, 0);

        // Dock at the top: the menu hangs below it.
        QVERIFY(launcherPlacementFor(true, QStringLiteral("top"), 56, 0).atTop);

        // Out-of-range settings are bounded as the dock bounds them.
        QCOMPARE(launcherPlacementFor(true, QStringLiteral("bottom"), 500, 9999).verticalMargin, 6 + 84 + 6);
        QCOMPARE(launcherPlacementFor(true, QStringLiteral("bottom"), 0, -5).leftMargin, 0);
    }

    void testSettingsInputsAreCheckedBeforeTheyReachFilesAndPaths()
    {
        // A D-Bus object path is built from the device name.
        QVERIFY(isKwinInputDeviceName(QStringLiteral("event21")));
        QVERIFY(!isKwinInputDeviceName(QStringLiteral("event21/../x")));
        QVERIFY(!isKwinInputDeviceName(QStringLiteral("mouse0")));
        QVERIFY(!isKwinInputDeviceName(QString()));

        // An autostart entry never leaves ~/.config/autostart.
        QVERIFY(isSafeAutostartFileName(QStringLiteral("zen.desktop")));
        QVERIFY(!isSafeAutostartFileName(QStringLiteral("../../.bashrc.desktop")));
        QVERIFY(!isSafeAutostartFileName(QStringLiteral("sub/dir.desktop")));
        QVERIFY(!isSafeAutostartFileName(QStringLiteral(".hidden.desktop")));
        QVERIFY(!isSafeAutostartFileName(QStringLiteral(".desktop")));
        QVERIFY(!isSafeAutostartFileName(QStringLiteral("notes.txt")));

        QCOMPARE(boundedPointerSpeed(5.0), 1.0);
        QCOMPARE(boundedPointerSpeed(-5.0), -1.0);
        QCOMPARE(boundedCursorSize(0), 16);
        QCOMPARE(boundedCursorSize(26), 24);
        QCOMPARE(boundedCursorSize(1000), 96);
        QCOMPARE(boundedNightTemperature(100), 1000);
        QCOMPARE(boundedNightTemperature(99999), 6500);
        QCOMPARE(boundedNightTemperature(4500), 4500);
    }

    void testCursorThemesAreFoundByTheirCursorsFolder()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir root(tmp.path());
        QVERIFY(root.mkpath(QStringLiteral("Aether-Glass/cursors")));
        QVERIFY(root.mkpath(QStringLiteral("hicolor/scalable")));      // an icon theme: not a cursor theme
        QVERIFY(root.mkpath(QStringLiteral("Plain/cursors")));
        {
            QFile f(root.filePath(QStringLiteral("Aether-Glass/index.theme")));
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            QTextStream(&f) << "[Icon Theme]\nName=Aether Glass\n";
        }
        const QVariantList themes = discoverCursorThemes({tmp.path()});
        QCOMPARE(themes.size(), 2);
        QCOMPARE(themes.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Aether Glass"));
        QCOMPARE(themes.at(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("Aether-Glass"));
        QCOMPARE(themes.at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Plain"));

        // The first directory wins when a theme is installed twice.
        QTemporaryDir other;
        QVERIFY(QDir(other.path()).mkpath(QStringLiteral("Plain/cursors")));
        QCOMPARE(discoverCursorThemes({tmp.path(), other.path()}).size(), 2);
    }

    void testNmcliTerseOutputKeepsEscapedColons()
    {
        QCOMPARE(splitNmcliTerse(QStringLiteral("Freebox:ae1fe777:802-11-wireless::no")),
                 (QStringList{QStringLiteral("Freebox"), QStringLiteral("ae1fe777"), QStringLiteral("802-11-wireless"),
                              QString(), QStringLiteral("no")}));
        // A name that holds a colon arrives escaped.
        QCOMPARE(splitNmcliTerse(QStringLiteral("Bureau\\: 2.4G:uuid:wifi")).first(), QStringLiteral("Bureau: 2.4G"));
        QCOMPARE(splitNmcliTerse(QStringLiteral("a\\\\b:c")), (QStringList{QStringLiteral("a\\b"), QStringLiteral("c")}));
    }

    void testNetworkFormIsCheckedBeforeNmcliSeesIt()
    {
        QVERIFY(isValidIpv4(QStringLiteral("192.168.1.50")));
        QVERIFY(!isValidIpv4(QStringLiteral("192.168.1.256")));
        QVERIFY(!isValidIpv4(QStringLiteral("192.168.1")));
        QVERIFY(!isValidIpv4(QStringLiteral("1.1.1.1 ; reboot")));
        QVERIFY(!isValidIpv4(QStringLiteral("::1")));
        QVERIFY(isNmUuid(QStringLiteral("29b25142-338d-3181-aeee-112a20841372")));
        QVERIFY(!isNmUuid(QStringLiteral("--help")));

        bool ok = false;
        QCOMPARE(parseDnsServers(QStringLiteral("1.1.1.1, 9.9.9.9"), &ok), (QStringList{QStringLiteral("1.1.1.1"), QStringLiteral("9.9.9.9")}));
        QVERIFY(ok);
        parseDnsServers(QStringLiteral("1.1.1.1 example.com"), &ok);
        QVERIFY(!ok);
        parseDnsServers(QStringLiteral("1.1.1.1 1.0.0.1 8.8.8.8 8.8.4.4"), &ok);
        QVERIFY(!ok);
        QVERIFY(parseDnsServers(QStringLiteral("2606:4700:4700::1111"), &ok).size() == 1 && ok);

        QString error;
        // DHCP clears any fixed address and gateway.
        QVariantMap form{{QStringLiteral("method4"), QStringLiteral("auto")}, {QStringLiteral("dns"), QStringLiteral("1.1.1.1")},
                         {QStringLiteral("method6"), QStringLiteral("auto")}};
        QStringList args = buildConnectionModifyArgs(form, &error);
        QVERIFY2(!args.isEmpty(), qPrintable(error));
        QVERIFY(args.join(QLatin1Char(' ')).contains(QStringLiteral("ipv4.method auto ipv4.addresses  ipv4.gateway ")));
        QVERIFY(args.join(QLatin1Char(' ')).contains(QStringLiteral("ipv4.dns 1.1.1.1")));

        // A fixed address needs a valid address, prefix and gateway.
        form = {{QStringLiteral("method4"), QStringLiteral("manual")}, {QStringLiteral("address"), QStringLiteral("10.0.0.5")},
                {QStringLiteral("prefix"), 24}, {QStringLiteral("gateway"), QStringLiteral("10.0.0.1")},
                {QStringLiteral("dns"), QStringLiteral("9.9.9.9 2606:4700:4700::1111")}, {QStringLiteral("method6"), QStringLiteral("disabled")}};
        args = buildConnectionModifyArgs(form, &error);
        QVERIFY2(!args.isEmpty(), qPrintable(error));
        const QString joined = args.join(QLatin1Char(' '));
        QVERIFY(joined.contains(QStringLiteral("ipv4.addresses 10.0.0.5/24")));
        QVERIFY(joined.contains(QStringLiteral("ipv4.dns 9.9.9.9")));            // IPv4 servers to ipv4.dns
        QVERIFY(joined.contains(QStringLiteral("ipv6.dns 2606:4700:4700::1111"))); // the others to ipv6.dns
        QVERIFY(joined.contains(QStringLiteral("ipv6.method disabled")));

        for (const QVariantMap &bad : {
                 QVariantMap{{QStringLiteral("method4"), QStringLiteral("manual")}, {QStringLiteral("address"), QStringLiteral("10.0.0.300")}, {QStringLiteral("prefix"), 24}},
                 QVariantMap{{QStringLiteral("method4"), QStringLiteral("manual")}, {QStringLiteral("address"), QStringLiteral("10.0.0.5")}, {QStringLiteral("prefix"), 33}},
                 QVariantMap{{QStringLiteral("method4"), QStringLiteral("manual")}, {QStringLiteral("address"), QStringLiteral("10.0.0.5")}, {QStringLiteral("prefix"), 24}, {QStringLiteral("gateway"), QStringLiteral("not-an-ip")}},
                 QVariantMap{{QStringLiteral("method4"), QStringLiteral("shared")}},
                 QVariantMap{{QStringLiteral("method4"), QStringLiteral("auto")}, {QStringLiteral("method6"), QStringLiteral("link-local; x")}} }) {
            error.clear();
            QVERIFY(buildConnectionModifyArgs(bad, &error).isEmpty());
            QVERIFY(!error.isEmpty());
        }

        QVERIFY(isValidWpaPassphrase(QStringLiteral("motdepasse8")));
        QVERIFY(!isValidWpaPassphrase(QStringLiteral("court")));
        QVERIFY(!isValidWpaPassphrase(QString(64, QLatin1Char('x'))));
        QVERIFY(isValidWpaPassphrase(QString(64, QLatin1Char('a'))));  // 64 hexadecimal digits

        QCOMPARE(connectionKind(QStringLiteral("802-3-ethernet")), QStringLiteral("ethernet"));
        QCOMPARE(connectionKind(QStringLiteral("wireguard")), QStringLiteral("wireguard"));
        QCOMPARE(connectionKind(QStringLiteral("bridge")), QStringLiteral("other"));
    }

    void testVpnFilesAreRecognisedByTypeAndSize()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const auto write = [&tmp](const QString &name, const QByteArray &data) {
            QFile f(tmp.filePath(name));
            if (!f.open(QIODevice::WriteOnly)) return QString();
            f.write(data);
            return f.fileName();
        };
        QVERIFY(isImportableVpnFile(write(QStringLiteral("work.ovpn"), "client\n")));
        QVERIFY(isImportableVpnFile(write(QStringLiteral("wg0.conf"), "[Interface]\n")));
        QVERIFY(!isImportableVpnFile(write(QStringLiteral("notes.txt"), "x")));
        QVERIFY(!isImportableVpnFile(write(QStringLiteral("empty.ovpn"), "")));
        QVERIFY(!isImportableVpnFile(tmp.path()));
        QVERIFY(!isImportableVpnFile(tmp.filePath(QStringLiteral("missing.ovpn"))));
        QCOMPARE(vpnImportType(QStringLiteral("/x/work.OVPN")), QStringLiteral("openvpn"));
        QCOMPARE(vpnImportType(QStringLiteral("/x/wg0.conf")), QStringLiteral("wireguard"));
    }

    void testWallpaperFilesAreCheckedByTypeAndSize()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const auto write = [&tmp](const QString &name, const QByteArray &data) {
            QFile f(tmp.filePath(name));
            if (!f.open(QIODevice::WriteOnly)) return QString();
            f.write(data);
            return f.fileName();
        };
        QVERIFY(isUsableWallpaperFile(write(QStringLiteral("a.JPG"), "x")));
        QVERIFY(isUsableWallpaperFile(write(QStringLiteral("b.png"), "x")));
        QVERIFY(!isUsableWallpaperFile(write(QStringLiteral("c.svg"), "x")));
        QVERIFY(!isUsableWallpaperFile(write(QStringLiteral("d.png"), "")));
        QVERIFY(!isUsableWallpaperFile(write(QStringLiteral("e"), "x")));
        QVERIFY(!isUsableWallpaperFile(tmp.path()));
        QVERIFY(!isUsableWallpaperFile(tmp.filePath(QStringLiteral("absent.png"))));
    }

    void testDefaultAppsAreListedFromTheirDesktopEntries()
    {
        const QVariantMap browser = parseApplicationEntry(QStringLiteral(
            "[Desktop Entry]\nType=Application\nName=Firefox\nName[fr]=Firefox (fr)\nIcon=firefox\n"
            "MimeType=text/html;x-scheme-handler/https;x-scheme-handler/http;\n\n[Desktop Action new]\nName=Autre\n"));
        QCOMPARE(browser.value(QStringLiteral("name")).toString(), QStringLiteral("Firefox (fr)"));
        QCOMPARE(browser.value(QStringLiteral("icon")).toString(), QStringLiteral("firefox"));
        QVERIFY(browser.value(QStringLiteral("mimes")).toStringList().contains(QStringLiteral("x-scheme-handler/https")));

        // Hidden entries, links and entries without a name are not offered.
        QVERIFY(parseApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\nName=X\nNoDisplay=true\n")).isEmpty());
        QVERIFY(parseApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Link\nName=X\n")).isEmpty());
        QVERIFY(parseApplicationEntry(QStringLiteral("[Desktop Entry]\nType=Application\n")).isEmpty());

        QVERIFY(isKnownDefaultMime(QStringLiteral("inode/directory")));
        QVERIFY(!isKnownDefaultMime(QStringLiteral("x-scheme-handler/https --evil")));
        QVERIFY(!isKnownDefaultMime(QString()));
    }

    void testWifiScanListsEachNetworkOnceStrongestFirst()
    {
        const auto net = [](const QString &ssid, int signal, bool active) {
            return QVariant(QVariantMap{{QStringLiteral("ssid"), ssid}, {QStringLiteral("signal"), signal},
                                        {QStringLiteral("active"), active}, {QStringLiteral("security"), QStringLiteral("WPA2")}});
        };
        // "Bureau: 2.4G" holds a colon; "Box" is seen by two access points.
        const QVariantList merged = collapseWifiNetworks(
            {net(QStringLiteral("Box"), 40, false), net(QStringLiteral("Bureau: 2.4G"), 70, false),
             net(QStringLiteral("Box"), 85, false), net(QStringLiteral("Maison"), 20, true)}, 30);
        QCOMPARE(merged.size(), 3);
        QCOMPARE(merged.at(0).toMap().value(QStringLiteral("ssid")).toString(), QStringLiteral("Maison")); // connected first
        QCOMPARE(merged.at(1).toMap().value(QStringLiteral("ssid")).toString(), QStringLiteral("Box"));
        QCOMPARE(merged.at(1).toMap().value(QStringLiteral("signal")).toInt(), 85);
        QCOMPARE(merged.at(2).toMap().value(QStringLiteral("ssid")).toString(), QStringLiteral("Bureau: 2.4G"));
        QCOMPARE(collapseWifiNetworks({net(QStringLiteral("a"), 1, false), net(QStringLiteral("b"), 2, false)}, 1).size(), 1);
    }

    void testKeyboardLayoutsAreReadFromTheXkbRegistry()
    {
        QByteArray xml =
            "<?xml version=\"1.0\"?><xkbConfigRegistry><modelList><model><configItem><name>pc105</name>"
            "<description>Generic 105-key PC</description></configItem></model></modelList><layoutList>"
            "<layout><configItem><name>fr</name><description>French</description></configItem><variantList>"
            "<variant><configItem><name>oss</name><description>French (alt.)</description></configItem></variant>"
            "</variantList></layout>"
            "<layout><configItem><name>us</name><description>English (US)</description></configItem><variantList>"
            "<variant><configItem><name>dvorak</name><description>English (Dvorak)</description></configItem></variant>"
            "</variantList></layout></layoutList></xkbConfigRegistry>";
        QBuffer buffer(&xml);
        QVERIFY(buffer.open(QIODevice::ReadOnly));
        const QList<XkbLayoutEntry> entries = parseXkbRegistry(&buffer);
        QCOMPARE(entries.size(), 4);                       // the keyboard model is not a layout
        QCOMPARE(entries.at(0).id, QStringLiteral("fr"));
        QCOMPARE(entries.at(1).id, QStringLiteral("fr(oss)"));
        QCOMPARE(entries.at(1).label, QStringLiteral("French (alt.)"));
        QCOMPARE(entries.at(3).id, QStringLiteral("us(dvorak)"));

        QCOMPARE(searchXkbLayouts(entries, QStringLiteral("dvorak"), 8).size(), 1);
        QCOMPARE(searchXkbLayouts(entries, QStringLiteral("FRENCH"), 8).size(), 2);
        QCOMPARE(searchXkbLayouts(entries, QStringLiteral("french"), 8).first().id, QStringLiteral("fr")); // shortest label first
        QVERIFY(searchXkbLayouts(entries, QString(), 8).isEmpty());
        QCOMPARE(searchXkbLayouts(entries, QStringLiteral("e"), 2).size(), 2);

        QVERIFY(isValidXkbLayoutId(QStringLiteral("fr(oss)")));
        QVERIFY(isValidXkbLayoutId(QStringLiteral("us(dvorak-intl)")));
        QVERIFY(isValidXkbLayoutId(QStringLiteral("latam")));
        QVERIFY(!isValidXkbLayoutId(QStringLiteral("fr,us")));          // a list, not one layout
        QVERIFY(!isValidXkbLayoutId(QStringLiteral("fr(oss")));
        QVERIFY(!isValidXkbLayoutId(QStringLiteral("f")));
        QVERIFY(!isValidXkbLayoutId(QStringLiteral("fr\nUse=false")));
        QCOMPARE(xkbBaseLayout(QStringLiteral("fr(oss)")), QStringLiteral("fr"));
    }

    void testTwelveHourFormatsAreRecognised()
    {
        QVERIFY(!timeFormatIsTwelveHour(QStringLiteral("HH:mm")));
        QVERIFY(timeFormatIsTwelveHour(QStringLiteral("h:mm AP")));
        QVERIFY(timeFormatIsTwelveHour(QStringLiteral("h:mm a")));
    }

    void testAppIdentityRefreshPicksUpEditedEntries()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("demo.desktop"));
        const auto write = [&path](const QString &name) {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text));
            QTextStream(&f) << "[Desktop Entry]\nType=Application\nName=" << name << "\nExec=demo\n";
        };
        write(QStringLiteral("Avant"));
        AppIdentityIndex index({tmp.path()});
        QCOMPARE(index.lookup(QStringLiteral("demo")).name, QStringLiteral("Avant"));

        write(QStringLiteral("Apres"));
        QCOMPARE(index.lookup(QStringLiteral("demo")).name, QStringLiteral("Avant")); // stale until refreshed
        index.refresh();
        QCOMPARE(index.lookup(QStringLiteral("demo")).name, QStringLiteral("Apres"));

        QVERIFY(QFile::remove(path));
        index.refresh();
        QVERIFY(index.lookup(QStringLiteral("demo")).desktopId.isEmpty());
    }

    void testDesktopItemsModelListsSortsAndCreatesFolders()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(QDir(tmp.path()).mkdir(QStringLiteral("Projets")));

        {
            QFile f(tmp.filePath(QStringLiteral("notes.txt")));
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            f.write("hello");
        }
        {
            QFile f(tmp.filePath(QStringLiteral("heroic.desktop")));
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            QTextStream out(&f);
            out << "[Desktop Entry]\n"
                << "Type=Application\n"
                << "Name=Heroic\n"
                << "Icon=com.heroicgameslauncher.hgl\n"
                << "Exec=/usr/bin/true\n";
        }

        DesktopItemsModel model;
        model.setDirectoryPath(tmp.path());
        QCOMPARE(model.rowCount(), 3);

        // Order: directories first, then .desktop shortcuts, then regular files.
        QCOMPARE(model.data(model.index(0), DesktopItemsModel::NameRole).toString(), QStringLiteral("Projets"));
        QCOMPARE(model.data(model.index(0), DesktopItemsModel::IsDirectoryRole).toBool(), true);
        QCOMPARE(model.data(model.index(1), DesktopItemsModel::NameRole).toString(), QStringLiteral("Heroic"));
        QCOMPARE(model.data(model.index(1), DesktopItemsModel::IsDesktopFileRole).toBool(), true);
        QCOMPARE(model.data(model.index(2), DesktopItemsModel::NameRole).toString(), QStringLiteral("notes.txt"));

        QVERIFY(model.createFolder(QStringLiteral("Nouveau dossier")));
        QVERIFY(model.createFolder(QStringLiteral("Nouveau dossier")));
        QCOMPARE(model.rowCount(), 5);
        QVERIFY(QDir(tmp.path()).exists(QStringLiteral("Nouveau dossier")));
        QVERIFY(QDir(tmp.path()).exists(QStringLiteral("Nouveau dossier 2")));

        // A folder name never leaves the directory, whatever the caller passes.
        QVERIFY(model.createFolder(QStringLiteral("../evasion")));
        QVERIFY(!QDir(tmp.path()).exists(QStringLiteral("../evasion")));
        QVERIFY(QDir(tmp.path()).exists(QStringLiteral("..-evasion")));
        QVERIFY(model.createFolder(QStringLiteral("..")));
        QVERIFY(QDir(tmp.path()).exists(QStringLiteral("Nouveau dossier 3")));
    }

    void testOnlyAetherBinariesMayCallTheAetherNotificationMethods()
    {
        QVERIFY(SystemTrayBackend::isAetherExecutable(QStringLiteral("/usr/local/bin/aether-control-panel")));
        QVERIFY(SystemTrayBackend::isAetherExecutable(QStringLiteral("/home/u/build/bin/aether-dock")));
        // The proxy that stands for a sandboxed application, and look-alikes.
        QVERIFY(!SystemTrayBackend::isAetherExecutable(QStringLiteral("/usr/bin/xdg-dbus-proxy")));
        QVERIFY(!SystemTrayBackend::isAetherExecutable(QStringLiteral("/usr/bin/evil-aether-dock")));
        QVERIFY(!SystemTrayBackend::isAetherExecutable(QStringLiteral("/tmp/aether/evil")));
        QVERIFY(!SystemTrayBackend::isAetherExecutable(QString()));
    }

    void testNotificationsServerAndPersistence()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QByteArray prevConfigHome = qgetenv("XDG_CONFIG_HOME");
        qputenv("XDG_CONFIG_HOME", tmp.path().toUtf8());

        {
            SystemTrayBackend server;
            const QStringList info = SystemTrayBackend::serverInformation();
            QCOMPARE(info.size(), 4);
            QCOMPARE(info.at(0), QStringLiteral("Aether Desktop"));
            QCOMPARE(info.at(1), QStringLiteral("Aether"));
            QCOMPARE(info.at(3), QStringLiteral("1.2"));

            const QStringList caps = server.GetCapabilities();
            QVERIFY(caps.contains(QStringLiteral("actions")));
            QVERIFY(caps.contains(QStringLiteral("body")));
            QVERIFY(caps.contains(QStringLiteral("persistence")));

            const uint id1 = server.Notify(
                QStringLiteral("Thunderbird"),
                0,
                QStringLiteral("thunderbird"),
                QStringLiteral("Nouveau message"),
                QStringLiteral("<b>Bonjour</b><br>Réunion à 14h"),
                {QStringLiteral("default"), QStringLiteral("Ouvrir"), QStringLiteral("reply"), QStringLiteral("Répondre")},
                QVariantMap{{QStringLiteral("urgency"), 2}, {QStringLiteral("desktop-entry"), QStringLiteral("org.mozilla.Thunderbird")}},
                -1);
            QVERIFY(id1 >= 1);
            QCOMPARE(server.notificationCount(), 1);

            // Second instance simulates aether-control-panel reading persisted notifications.
            SystemTrayBackend panelClient;
            QCOMPARE(panelClient.notificationCount(), 1);
            const QVariantMap item = panelClient.notifications().first().toMap();
            QCOMPARE(item.value(QStringLiteral("appName")).toString(), QStringLiteral("Thunderbird"));
            QCOMPARE(item.value(QStringLiteral("summary")).toString(), QStringLiteral("Nouveau message"));
            QCOMPARE(item.value(QStringLiteral("body")).toString(), QStringLiteral("Bonjour\nRéunion à 14h"));
            QCOMPARE(item.value(QStringLiteral("urgency")).toInt(), 2);
            QCOMPARE(item.value(QStringLiteral("hasDefaultAction")).toBool(), true);
            QCOMPARE(item.value(QStringLiteral("actions")).toList().size(), 2);

            // Replacing existing notification keeps count at 1.
            const uint id1Replaced = server.Notify(
                QStringLiteral("Thunderbird"), id1, QStringLiteral("thunderbird"),
                QStringLiteral("Message mis à jour"), QString(), {}, {}, -1);
            QCOMPARE(id1Replaced, id1);
            QCOMPARE(server.notificationCount(), 1);

            server.dismissNotification(id1);
            QCOMPARE(server.notificationCount(), 0);
        }

        if (prevConfigHome.isEmpty()) {
            qunsetenv("XDG_CONFIG_HOME");
        } else {
            qputenv("XDG_CONFIG_HOME", prevConfigHome);
        }
    }

    void testSystemEventMonitorParsers()
    {
        const QString dnfSample = QStringLiteral(
            "Last metadata expiration check: 0:12:00 ago.\n"
            "\n"
            "kwin.x86_64                   6.8.5-1.fc45   updates\n"
            "mesa-dri-drivers.x86_64       25.0.2-1.fc45  updates\n"
            "Obsoleting Packages\n"
            "old-pkg.noarch                1.0-1.fc45     fedora\n");
        QCOMPARE(SystemEventMonitor::parseDnfCheckUpdateCount(dnfSample), 3);

        const QString flatpakSample = QStringLiteral(
            "Application ID\n"
            "com.heroicgameslauncher.hgl\n"
            "app.zen_browser.zen\n");
        QCOMPARE(SystemEventMonitor::parseFlatpakUpdateCount(flatpakSample), 2);

        QCOMPARE(SystemEventMonitor::formatByteSize(32ULL * 1024 * 1024 * 1024), QStringLiteral("32.0 Go"));
        QCOMPARE(SystemEventMonitor::formatByteSize(512ULL * 1024 * 1024), QStringLiteral("512 Mo"));
        QCOMPARE(SystemEventMonitor::formatByteSize(2ULL * 1024 * 1024 * 1024 * 1024), QStringLiteral("2.0 To"));
    }
};

QTEST_GUILESS_MAIN(TestComponents)

#include "tst_components.moc"
