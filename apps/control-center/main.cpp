#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>

#include "AetherQmlPaths.h"
#include <QQmlContext>

#include "ThemeIconProvider.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-settings"));
    // Lets Wayland report a real app_id: KWin and the portals can then associate the window
    // with its .desktop file (icon in switchers, window rules, portal registration).
    app.setDesktopFileName(QStringLiteral("aether-settings"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("aether-settings"),
                                       QIcon(QStringLiteral(":/aether/icons/settings.svg"))));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    int initialPage = 0;
    for (const QString &arg : app.arguments()) {
        if (arg.startsWith(QStringLiteral("--page="))) {
            initialPage = arg.mid(7).toInt();
        }
    }

    QQmlApplicationEngine engine;
    addAetherQmlImportPath(engine, QStringLiteral("Aether.SettingsApp"));
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider());
    engine.rootContext()->setContextProperty(QStringLiteral("initialSettingsPage"), initialPage);
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
    );
    engine.loadFromModule("Aether.SettingsApp", "SettingsWindow");

    return app.exec();
}
