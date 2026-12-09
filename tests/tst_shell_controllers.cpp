#include <QCoreApplication>
#include <QPainter>
#include <QProcess>
#include <QScreen>
#include <QWindow>
#include <QTest>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QSettings>
#include <QRegularExpression>
#include <QScopeGuard>

#include "AetherSettings.h"
#include "AppLauncher.h"
#include "DesktopAppModel.h"
#include "DockController.h"
#include "SnapController.h"
#include "StoreBackend.h"
#include "ThemeIconProvider.h"
#include "WindowScreen.h"

class TestShellControllers : public QObject
{
    Q_OBJECT

private:
    // ---- Toggle of the utility windows (start button) -------------------------------------------
    // A stand-in executable (a copy of `sleep`) named like a utility, next to the test binary, so that
    // the real aether-launcher is never started.
    static QString standInPath()
    {
        return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("aether-test-utility"));
    }
    static QStringList standInInstances()
    {
        QProcess pgrep;
        pgrep.start(QStringLiteral("pgrep"), {QStringLiteral("-f"),
                                              DockController::utilityProcessPattern(standInPath())});
        pgrep.waitForFinished(5000);
        return QString::fromLocal8Bit(pgrep.readAllStandardOutput()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    }
    static bool waitForInstances(bool present)
    {
        for (int i = 0; i < 100; ++i) {
            if (standInInstances().isEmpty() != present) {
                return true;
            }
            QTest::qWait(50);
        }
        return false;
    }
    static void killStandIns()
    {
        QProcess::execute(QStringLiteral("pkill"), {QStringLiteral("-f"),
                                                    DockController::utilityProcessPattern(standInPath())});
    }

    static bool installStandIn()
    {
        QFile::remove(standInPath());
        const QString sleepBin = QStandardPaths::findExecutable(QStringLiteral("sleep"));
        return !sleepBin.isEmpty() && QFile::copy(sleepBin, standInPath());
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QFile::remove(AetherSettings().configFilePath());
    }

    void testSettingsPersistenceAndClamping()
    {
        AetherSettings settings;
        QVERIFY(QFile::exists(settings.configFilePath()));

        settings.setGlassOpacity(0.01);
        QCOMPARE(settings.glassOpacity(), 0.10);

        settings.setGlassOpacity(2.5);
        QCOMPARE(settings.glassOpacity(), 1.0);

        settings.setDockFullWidth(false);
        settings.setDockCentered(true);
        settings.setUseDistroLogo(true);

        AetherSettings reloaded;
        QCOMPARE(reloaded.dockFullWidth(), false);
        QCOMPARE(reloaded.dockCentered(), true);
        QCOMPARE(reloaded.useDistroLogo(), true);

        settings.setDockHeight(72);
        settings.setDockSideMargin(24);
        settings.setDockCornerRadius(20);
        settings.setDockPosition(QStringLiteral("top"));

        const int initialPinned = settings.pinnedApps().size();
        settings.pinApp(QStringLiteral("test.desktop"), QStringLiteral("Test"), QStringLiteral("test-icon"), {QStringLiteral("true")});
        QVERIFY(settings.isPinned(QStringLiteral("test.desktop")));
        QCOMPARE(settings.pinnedApps().size(), initialPinned + 1);
        settings.movePinnedApp(initialPinned, 0);
        QCOMPARE(settings.pinnedApps().first().toMap().value(QStringLiteral("id")).toString(), QStringLiteral("test.desktop"));
        settings.unpinApp(QStringLiteral("test.desktop"));
        QVERIFY(!settings.isPinned(QStringLiteral("test.desktop")));
        QCOMPARE(settings.pinnedApps().size(), initialPinned);
    }

    void testDockControllerLogoResolution()
    {
        DockController controller;
        QVERIFY(controller.fullWidth());
        QVERIFY(!controller.centered());
        QCOMPARE(controller.resolvedStartLogo(), QStringLiteral("qrc:/qt/qml/Aether/Dock/aether-logo.svg"));

        controller.setUseDistroLogo(true);
        QVERIFY(controller.resolvedStartLogo().startsWith(QStringLiteral("image://theme/")));

        controller.setCustomLogoPath(QStringLiteral("file:///tmp/custom.svg"));
        QCOMPARE(controller.resolvedStartLogo(), QStringLiteral("file:///tmp/custom.svg"));
    }

    // Brings its own executables: the test must not depend on what the machine has installed.
    void testAppLauncherResolvesExecutables()
    {
        QTemporaryDir tools;
        QVERIFY(tools.isValid());
        const QStringList names = {QStringLiteral("aether-probe-file-manager"), QStringLiteral("aether-probe-terminal")};
        for (const QString &name : names) {
            QFile file(tools.path() + QLatin1Char('/') + name);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("#!/bin/sh\n");
            QVERIFY(QFile::setPermissions(file.fileName(),
                                          QFileDevice::ReadOwner | QFileDevice::ExeOwner | QFileDevice::ReadGroup
                                              | QFileDevice::ExeGroup | QFileDevice::ReadOther | QFileDevice::ExeOther));
        }
        const QByteArray originalPath = qgetenv("PATH");
        QByteArray path = QFile::encodeName(tools.path());
        path += ':';
        path += originalPath;
        qputenv("PATH", path);
        const auto restorePath = qScopeGuard([&originalPath] { qputenv("PATH", originalPath); });

        AppLauncher launcher;
        // The first candidate that exists wins; empty candidates are skipped.
        QCOMPARE(launcher.resolveExecutable({QString(), QStringLiteral("aether-probe-terminal")}),
                 tools.filePath(QStringLiteral("aether-probe-terminal")));
        QCOMPARE(launcher.resolveExecutable({QStringLiteral("does-not-exist-123"), QStringLiteral("aether-probe-file-manager")}),
                 tools.filePath(QStringLiteral("aether-probe-file-manager")));
        QVERIFY(launcher.resolveExecutable({QStringLiteral("does-not-exist-123")}).isEmpty());
    }

    // Brings its own entries: the test must not depend on what the machine has installed.
    void testDesktopAppModelDiscoversAndFilters()
    {
        const QString applicationsDir = QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation);
        QVERIFY(QDir().mkpath(applicationsDir));
        const QStringList ids = {QStringLiteral("zq-aetherprobe-terminal.desktop"),
                                 QStringLiteral("zq-aetherprobe-editor.desktop")};
        for (const QString &id : ids) {
            QFile file(applicationsDir + QLatin1Char('/') + id);
            QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
            file.write("[Desktop Entry]\nType=Application\nName=Zq Aetherprobe\nExec=/bin/true\n");
        }
        // Removed whatever the assertions below decide.
        const auto removeEntries = qScopeGuard([&applicationsDir, &ids] {
            for (const QString &id : ids) {
                QFile::remove(applicationsDir + QLatin1Char('/') + id);
            }
        });

        DesktopAppModel model;
        QVERIFY(model.rowCount() >= int(ids.size()));
        const int totalCount = model.rowCount();

        model.setFilterText(QStringLiteral("Zq Aetherprobe"));
        QCOMPARE(model.rowCount(), int(ids.size()));

        model.setFilterText(QStringLiteral("nonexistent-app-xyz-999"));
        QCOMPARE(model.rowCount(), 0);

        model.setFilterText(QString());
        QCOMPARE(model.rowCount(), totalCount);

        const QStringList heroicArgs = DesktopAppModel::cleanExecArgs(QStringLiteral(
            "/usr/bin/flatpak run --branch=stable --arch=x86_64 --command=heroic-run "
            "--file-forwarding com.heroicgameslauncher.hgl @@u %u @@"));
        QCOMPARE(heroicArgs, (QStringList{
            QStringLiteral("/usr/bin/flatpak"),
            QStringLiteral("run"),
            QStringLiteral("--branch=stable"),
            QStringLiteral("--arch=x86_64"),
            QStringLiteral("--command=heroic-run"),
            QStringLiteral("com.heroicgameslauncher.hgl")
        }));
    }

    void testSnapControllerGeneratesLayouts()
    {
        const QString s2 = SnapController::generateKWinScript(SnapController::TwoColumns);
        QVERIFY(s2.contains(QStringLiteral("KWin.PlacementArea")));
        QVERIFY(s2.contains(QStringLiteral("[0.5, 0, 0.5, 1.0]")));

        const QString s3 = SnapController::generateKWinScript(SnapController::MainPlusTwo);
        QVERIFY(s3.contains(QStringLiteral("[0.55, 0.5, 0.45, 0.5]")));

        const QString s4 = SnapController::generateKWinScript(SnapController::FourCorners);
        QVERIFY(s4.contains(QStringLiteral("[0.5, 0.5, 0.5, 0.5]")));
    }

    void testStoreBackendParsers()
    {
        const auto dnf = StoreBackend::parseDnfUpdates(
            QStringLiteral("mesa-dri-drivers.x86_64   26.2.8-1.fc45   updates\n"));
        QCOMPARE(dnf.size(), 1);
        QCOMPARE(dnf.first().toMap().value(QStringLiteral("source")).toString(), QStringLiteral("DNF"));

        const auto flatpak = StoreBackend::parseFlatpakUpdates(
            QStringLiteral("Blender\torg.blender.Blender\t4.3.0\n"));
        QCOMPARE(flatpak.size(), 1);
        QCOMPARE(flatpak.first().toMap().value(QStringLiteral("id")).toString(), QStringLiteral("org.blender.Blender"));

        const auto snap = StoreBackend::parseSnapUpdates(
            QStringLiteral("Name   Version  Rev  Tracking  Publisher  Notes\nfirefox  134.0  5500  latest/stable  mozilla  -\n"));
        QCOMPARE(snap.size(), 1);
        QCOMPARE(snap.first().toMap().value(QStringLiteral("source")).toString(), QStringLiteral("Snap"));
    }

    void testUtilityProcessPatternMatchesOnlyTheUtility()
    {
        const QRegularExpression re(DockController::utilityProcessPattern(QStringLiteral("/opt/aether/bin/aether-launcher")));
        QVERIFY(re.isValid());
        QVERIFY(re.match(QStringLiteral("/opt/aether/bin/aether-launcher")).hasMatch());
        QVERIFY(re.match(QStringLiteral("/opt/aether/bin/aether-launcher --page=2")).hasMatch());
        QVERIFY(!re.match(QStringLiteral("/opt/aether/bin/aether-launcher-helper")).hasMatch());
        QVERIFY(!re.match(QStringLiteral("tail -f /tmp/aether-launcher.log")).hasMatch());
        QVERIFY(!re.match(QStringLiteral("bash -c /opt/aether/bin/aether-launcher")).hasMatch());
        QVERIFY(!re.match(QStringLiteral("vim /home/user/shell/launcher/main.cpp")).hasMatch());
    }

    // The menu opened on the primary screen whatever the bar that was clicked.
    void testShellWindowOpensOnTheNamedScreen()
    {
        QCOMPARE(screenNameFromArguments({QStringLiteral("/usr/local/bin/aether-launcher"),
                                          QStringLiteral("--screen"), QStringLiteral("HDMI-A-2")}),
                 QStringLiteral("HDMI-A-2"));
        QCOMPARE(screenNameFromArguments({QStringLiteral("/usr/local/bin/aether-control-panel"),
                                          QStringLiteral("--page=3"), QStringLiteral("--screen"), QStringLiteral("DP-1")}),
                 QStringLiteral("DP-1"));

        // A keyboard shortcut starts the window without a screen; an option without a value names none.
        QCOMPARE(screenNameFromArguments({QStringLiteral("/usr/local/bin/aether-launcher")}), QString());
        QCOMPARE(screenNameFromArguments({QStringLiteral("/usr/local/bin/aether-launcher"),
                                          QStringLiteral("--screen")}), QString());

        QCOMPARE(screenArguments(QStringLiteral("HDMI-A-2")),
                 (QStringList{QStringLiteral("--screen"), QStringLiteral("HDMI-A-2")}));
        QCOMPARE(screenArguments(QString()), QStringList());

        // What a bar asks for is what is read back, with or without another argument before.
        QCOMPARE(screenNameFromArguments(screenArguments(QStringLiteral("HDMI-A-2"))),
                 QStringLiteral("HDMI-A-2"));
        QCOMPARE(screenNameFromArguments(QStringList{QStringLiteral("--page=3")} + screenArguments(QStringLiteral("DP-1"))),
                 QStringLiteral("DP-1"));

        // The named screen, else the one KWin reports as active.
        QCOMPARE(screenNameForShellWindow({QString(), QStringLiteral("--screen"), QStringLiteral("HDMI-A-2")},
                                           QStringLiteral("HDMI-A-1")),
                 QStringLiteral("HDMI-A-2"));
        QCOMPARE(screenNameForShellWindow({QString()}, QStringLiteral("HDMI-A-1")), QStringLiteral("HDMI-A-1"));
        QCOMPARE(screenNameForShellWindow({QString(), QStringLiteral("--screen")}, QStringLiteral("HDMI-A-1")),
                 QStringLiteral("HDMI-A-1"));

        // A name that no screen carries selects none: the compositor then chooses.
        QCOMPARE(screenForShellWindow({QString(), QStringLiteral("--screen"), QStringLiteral("no-such-screen")},
                                      QStringLiteral("no-such-screen")),
                 nullptr);
        QCOMPARE(screenNamed(QString()), nullptr);

        // Without a window, no screen; with one, the name of its screen.
        QWindow window;
        QVERIFY(window.screen());
        QCOMPARE(screenNameOf(nullptr), QString());
        QCOMPARE(screenNameOf(&window), window.screen()->name());
    }

    // The bars of two screens: a second click closes the window of this screen; a window shown on
    // the other screen gives way to the one requested here.
    void testToggleOpensThenClosesTheUtility()
    {
        QVERIFY(installStandIn());
        DockController dock;
        // `sleep` takes the duration as its argument: it plays a window that stays open.
        dock.toggleUtilityProcess(QStringLiteral("aether-test-utility"), {QStringLiteral("30")});
        QVERIFY(waitForInstances(true));
        dock.toggleUtilityProcess(QStringLiteral("aether-test-utility"), {QStringLiteral("30")});
        QVERIFY(waitForInstances(false));
        killStandIns();
        QFile::remove(standInPath());
    }

    // The bug: the utility closes itself when the press takes its focus, before the click ends; the
    // click used to open a new one. With the press recorded, the click closes and stays closed.
    void testClickAfterTheUtilityClosedItselfDoesNotReopenIt()
    {
        QVERIFY(installStandIn());
        DockController dock;
        dock.toggleUtilityProcess(QStringLiteral("aether-test-utility"), {QStringLiteral("30")});
        QVERIFY(waitForInstances(true));

        dock.snapshotUtility(QStringLiteral("aether-test-utility")); // the press
        killStandIns();                                             // loses focus, quits by itself
        QVERIFY(waitForInstances(false));
        dock.toggleUtilityProcess(QStringLiteral("aether-test-utility"), {QStringLiteral("30")}); // the click
        QTest::qWait(400);
        QVERIFY2(standInInstances().isEmpty(), "the click reopened a utility the user meant to close");

        // Without a recorded press the same click opens it, as before.
        dock.toggleUtilityProcess(QStringLiteral("aether-test-utility"), {QStringLiteral("30")});
        QVERIFY(waitForInstances(true));
        killStandIns();
        QFile::remove(standInPath());
    }

    // A press recorded earlier must not turn a later, unrelated click into a close.
    void testRecordedPressIsUsedOnce()
    {
        QVERIFY(installStandIn());
        DockController dock;
        dock.toggleUtilityProcess(QStringLiteral("aether-test-utility"), {QStringLiteral("30")});
        QVERIFY(waitForInstances(true));
        dock.snapshotUtility(QStringLiteral("aether-test-utility"));
        dock.toggleUtilityProcess(QStringLiteral("aether-test-utility"), {QStringLiteral("30")}); // closes
        QVERIFY(waitForInstances(false));
        dock.toggleUtilityProcess(QStringLiteral("aether-test-utility"), {QStringLiteral("30")}); // opens
        QVERIFY(waitForInstances(true));
        killStandIns();
        QFile::remove(standInPath());
    }

    // The tray icon menu attaches to the bar in screen coordinates, not in the bar's own.
    void testBarMenuAnchorIsInScreenCoordinates()
    {
        QWindow bar;
        QScreen *screen = bar.screen();
        QVERIFY(screen);
        const QRect geo = screen->geometry();
        bar.setWidth(400);
        bar.setHeight(56);

        DockController dock;
        dock.setTargetWindow(&bar);
        dock.setFullWidth(false);
        dock.setPosition(QStringLiteral("bottom"));
        bar.setWidth(400);
        bar.setHeight(56);
        QPoint p = dock.barMenuAnchor(100);
        // The controller sizes the bar itself: expect from the size it left.
        QCOMPARE(p.x(), geo.x() + (geo.width() - bar.width()) / 2 + 100);
        QCOMPARE(p.y(), geo.y() + geo.height() - 6 - bar.height());

        dock.setPosition(QStringLiteral("top"));
        p = dock.barMenuAnchor(100);
        QCOMPARE(p.y(), geo.y() + 6 + bar.height());

        dock.setFullWidth(true);
        p = dock.barMenuAnchor(100);
        QCOMPARE(p.x(), geo.x() + 8 + 100);          // default side margin
        QCOMPARE(p.y(), geo.y() + 6 + bar.height());  // full width: 6 px edge margin
    }

    void testUtilityRunsOnTheScreenOfItsBar()
    {
        const QString launcher = QStringLiteral("/usr/local/bin/aether-launcher ");

        QVERIFY(utilityRunsOnScreen({QStringLiteral("71 ") + launcher + QStringLiteral("--screen HDMI-A-2")},
                                    QStringLiteral("HDMI-A-2")));
        QVERIFY(!utilityRunsOnScreen({QStringLiteral("71 ") + launcher + QStringLiteral("--screen HDMI-A-1")},
                                     QStringLiteral("HDMI-A-2")));

        // Started by a keyboard shortcut: the window names no screen and counts for every bar.
        QVERIFY(utilityRunsOnScreen({QStringLiteral("71 ") + launcher}, QStringLiteral("HDMI-A-1")));
        QVERIFY(utilityRunsOnScreen({QStringLiteral("71 ") + launcher}, QStringLiteral("HDMI-A-2")));

        QVERIFY(utilityRunsOnScreen({QStringLiteral("71 ") + launcher + QStringLiteral("--screen HDMI-A-1"),
                                     QStringLiteral("72 ") + launcher + QStringLiteral("--screen HDMI-A-2")},
                                    QStringLiteral("HDMI-A-2")));
        QVERIFY(!utilityRunsOnScreen({}, QStringLiteral("HDMI-A-2")));

        // A bar that could not name its screen closes any instance, as the only bar used to.
        QVERIFY(utilityRunsOnScreen({QStringLiteral("71 ") + launcher + QStringLiteral("--screen HDMI-A-1")}, QString()));
        QVERIFY(!utilityRunsOnScreen({}, QString()));

        // The bar asks with the arguments of the window it wants; an instance on another screen
        // gives way to it, one on this screen is closed, one without a screen is closed too.
        const QString asked = screenNameFromArguments(screenArguments(QStringLiteral("HDMI-A-2")));
        QVERIFY(!utilityRunsOnScreen({QStringLiteral("71 ") + launcher + QStringLiteral("--screen HDMI-A-1")}, asked));
        QVERIFY(utilityRunsOnScreen({QStringLiteral("71 ") + launcher + QStringLiteral("--screen HDMI-A-2")}, asked));
        QVERIFY(utilityRunsOnScreen({QStringLiteral("71 ") + launcher}, asked));
    }

    void testSettingsBoundValuesReadFromTheFile()
    {
        AetherSettings settings;
        {
            QSettings s(settings.configFilePath(), QSettings::IniFormat);
            s.setValue(QStringLiteral("Appearance/themeMode"), 7);
            s.setValue(QStringLiteral("Appearance/glassOpacity"), 5.0);
            s.setValue(QStringLiteral("Dock/height"), 500);
            s.setValue(QStringLiteral("Dock/position"), QStringLiteral("left"));
            s.sync();
        }
        AetherSettings reloaded;
        QCOMPARE(reloaded.themeMode(), 2);
        QCOMPARE(reloaded.glassOpacity(), 1.0);
        QCOMPARE(reloaded.dockHeight(), 84);
        QCOMPARE(reloaded.dockPosition(), QStringLiteral("bottom"));
    }

    void testStoreBackendValidatesRepositoryInput()
    {
        QVERIFY(StoreBackend::isValidFlatpakRemoteName(QStringLiteral("flathub")));
        QVERIFY(StoreBackend::isValidFlatpakRemoteName(QStringLiteral("fedora-west_2")));
        QVERIFY(!StoreBackend::isValidFlatpakRemoteName(QStringLiteral("--user")));
        QVERIFY(!StoreBackend::isValidFlatpakRemoteName(QStringLiteral("two words")));
        QVERIFY(!StoreBackend::isValidFlatpakRemoteName(QStringLiteral("   ")));
        QVERIFY(StoreBackend::isValidRepoUrl(QStringLiteral("https://dl.flathub.org/repo/")));
        QVERIFY(!StoreBackend::isValidRepoUrl(QStringLiteral("http://example.org/repo")));
        QVERIFY(!StoreBackend::isValidRepoUrl(QStringLiteral("file:///etc")));
        QVERIFY(!StoreBackend::isValidRepoUrl(QStringLiteral("--disable-repo=https://example.org")));
        QVERIFY(!StoreBackend::isValidRepoUrl(QStringLiteral("https://user:secret@example.org/repo")));
        QVERIFY(StoreBackend::isValidCoprSlug(QStringLiteral("atim/starship")));
        QVERIFY(StoreBackend::isValidCoprSlug(QStringLiteral("group/sub/app.rpms")));
        QVERIFY(!StoreBackend::isValidCoprSlug(QStringLiteral("--enablerepo=*")));
        QVERIFY(!StoreBackend::isValidCoprSlug(QStringLiteral("owner")));
    }
    void testThemeIconProviderFlattensToTheRequestedColor()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QImage shape(16, 16, QImage::Format_ARGB32);
        shape.fill(Qt::transparent);
        QPainter shapePainter(&shape);
        shapePainter.fillRect(3, 3, 10, 10, Qt::black);
        shapePainter.end();
        const QString path = dir.filePath(QStringLiteral("icon.png"));
        QVERIFY(shape.save(path, "PNG"));

        ThemeIconProvider provider;
        QSize size;
        const QPixmap plain = provider.requestPixmap(path, &size, QSize(32, 32));
        const QPixmap flat = provider.requestPixmap(path + QStringLiteral("#ff0000"), &size, QSize(32, 32));
        QVERIFY(!plain.isNull());
        QCOMPARE(flat.size(), plain.size());

        const QImage img = flat.toImage();
        int opaque = 0;
        for (int y = 0; y < img.height(); ++y) {
            for (int x = 0; x < img.width(); ++x) {
                const QColor c = img.pixelColor(x, y);
                if (c.alpha() < 200) {
                    continue;
                }
                ++opaque;
                QVERIFY2(c.red() >= 250 && c.green() <= 10 && c.blue() <= 10,
                         "every opaque pixel must carry exactly the requested color");
            }
        }
        QVERIFY(opaque > 0);
    }
};

QTEST_MAIN(TestShellControllers)

#include "tst_shell_controllers.moc"
