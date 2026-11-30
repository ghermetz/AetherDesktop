#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "ThemeIconProvider.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-settings"));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    int initialPage = 0;
    for (const QString &arg : app.arguments()) {
        if (arg.startsWith(QStringLiteral("--page="))) {
            initialPage = arg.mid(7).toInt();
        }
    }

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral(AETHER_QML_IMPORT_DIR));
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
