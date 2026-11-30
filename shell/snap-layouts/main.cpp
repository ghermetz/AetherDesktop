#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "AetherQmlPaths.h"
#include <QQuickWindow>
#include <LayerShellQt/Window>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-snap-layouts"));
    // Lets Wayland report a real app_id: KWin and the portals can then associate the window
    // with its .desktop file (icon in switchers, window rules, portal registration).
    app.setDesktopFileName(QStringLiteral("aether-snap-layouts"));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    QQmlApplicationEngine engine;
    addAetherQmlImportPath(engine, QStringLiteral("Aether.SnapLayouts"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [](QObject *obj, const QUrl &) {
            auto *window = qobject_cast<QQuickWindow *>(obj);
            if (!window) {
                return;
            }
            if (auto *layerWindow = LayerShellQt::Window::get(window)) {
                layerWindow->setLayer(LayerShellQt::Window::LayerOverlay);
                layerWindow->setAnchors(LayerShellQt::Window::AnchorBottom);
                layerWindow->setMargins(QMargins(0, 0, 0, 10));
                layerWindow->setExclusiveZone(0);
                layerWindow->setKeyboardInteractivity(
                    LayerShellQt::Window::KeyboardInteractivityOnDemand);
                layerWindow->setScope(QStringLiteral("aether-snap-layouts"));
            }
            window->show();
        },
        Qt::DirectConnection
    );

    engine.loadFromModule("Aether.SnapLayouts", "SnapWindow");
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
