#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "AetherQmlPaths.h"
#include <QQuickWindow>
#include <LayerShellQt/Window>

#include "ThemeIconProvider.h"
#include "WindowScreen.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-launcher"));
    // Lets Wayland report a real app_id: KWin and the portals can then associate the window
    // with its .desktop file (icon in switchers, window rules, portal registration).
    app.setDesktopFileName(QStringLiteral("aether-launcher"));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    QQmlApplicationEngine engine;
    addAetherQmlImportPath(engine, QStringLiteral("Aether.Launcher"));
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider());
    // A layer-shell surface that names no screen opens on the primary one.
    QPointer<QScreen> screen = screenForShellWindow(app.arguments());
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [screen](QObject *obj, const QUrl &) {
            auto *window = qobject_cast<QQuickWindow *>(obj);
            if (!window) {
                return;
            }
            if (auto *layerWindow = LayerShellQt::Window::get(window)) {
                if (screen) {
                    window->setScreen(screen);
                    layerWindow->setScreen(screen);
                }
                layerWindow->setLayer(LayerShellQt::Window::LayerOverlay);
                layerWindow->setAnchors(LayerShellQt::Window::Anchors(
                    LayerShellQt::Window::AnchorBottom
                    | LayerShellQt::Window::AnchorLeft));
                layerWindow->setMargins(QMargins(8, 0, 0, 10));
                layerWindow->setExclusiveZone(0);
                layerWindow->setKeyboardInteractivity(
                    LayerShellQt::Window::KeyboardInteractivityOnDemand);
                layerWindow->setScope(QStringLiteral("aether-launcher"));
            }
            window->show();
            window->requestActivate();
        },
        Qt::DirectConnection
    );

    engine.loadFromModule("Aether.Launcher", "LauncherWindow");
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
