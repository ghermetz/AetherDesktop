#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "ThemeIconProvider.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-store"));
    // Lets Wayland report a real app_id: KWin and the portals can then associate the window
    // with its .desktop file (icon in switchers, window rules, portal registration).
    app.setDesktopFileName(QStringLiteral("aether-store"));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral(AETHER_QML_IMPORT_DIR));
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider());
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
    );
    engine.loadFromModule("Aether.Store", "StoreWindow");

    return app.exec();
}
