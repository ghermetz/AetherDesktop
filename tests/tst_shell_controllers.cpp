#include <QPainter>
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

class TestShellControllers : public QObject
{
    Q_OBJECT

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
