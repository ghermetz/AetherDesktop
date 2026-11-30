#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "AetherQmlPaths.h"
#include <QQuickWindow>
#include <LayerShellQt/Window>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-panel"));
    // Lets Wayland report a real app_id: KWin and the portals can then associate the window
    // with its .desktop file (icon in switchers, window rules, portal registration).
    app.setDesktopFileName(QStringLiteral("aether-panel"));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    const bool reserveSpace = app.arguments().contains(QStringLiteral("--exclusive"));

    QQmlApplicationEngine engine;
    addAetherQmlImportPath(engine, QStringLiteral("Aether.Panel"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [reserveSpace](QObject *obj, const QUrl &) {
            auto *window = qobject_cast<QQuickWindow *>(obj);
            if (!window) {
                return;
            }
            if (auto *layerWindow = LayerShellQt::Window::get(window)) {
                layerWindow->setLayer(LayerShellQt::Window::LayerTop);
                layerWindow->setAnchors(LayerShellQt::Window::Anchors(
                    LayerShellQt::Window::AnchorTop
                    | LayerShellQt::Window::AnchorLeft
                    | LayerShellQt::Window::AnchorRight));
                layerWindow->setExclusiveZone(reserveSpace ? 36 : 0);
                layerWindow->setKeyboardInteractivity(
                    LayerShellQt::Window::KeyboardInteractivityNone);
                layerWindow->setScope(QStringLiteral("aether-panel"));
            }
            window->show();
        },
        Qt::DirectConnection
    );

    engine.loadFromModule("Aether.Panel", "PanelWindow");
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
