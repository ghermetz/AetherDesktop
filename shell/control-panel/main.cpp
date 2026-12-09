#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "AetherQmlPaths.h"
#include <QQmlContext>
#include <QQuickWindow>
#include <LayerShellQt/Window>

#include "ThemeIconProvider.h"
#include "WindowScreen.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-control-panel"));
    // Lets Wayland report a real app_id: KWin and the portals can then associate the window
    // with its .desktop file (icon in switchers, window rules, portal registration).
    app.setDesktopFileName(QStringLiteral("aether-control-panel"));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    int initialPage = 0;
    for (const QString &arg : app.arguments()) {
        if (arg.startsWith(QStringLiteral("--page="))) {
            initialPage = arg.mid(7).toInt();
        }
    }

    QQmlApplicationEngine engine;
    addAetherQmlImportPath(engine, QStringLiteral("Aether.ControlPanel"));
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider());
    engine.rootContext()->setContextProperty(QStringLiteral("initialPanelPage"), initialPage);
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
                    LayerShellQt::Window::AnchorTop
                    | LayerShellQt::Window::AnchorRight
                    | LayerShellQt::Window::AnchorBottom));
                layerWindow->setMargins(QMargins(0, 8, 8, 10));
                layerWindow->setExclusiveZone(0);
                layerWindow->setKeyboardInteractivity(
                    LayerShellQt::Window::KeyboardInteractivityOnDemand);
                layerWindow->setScope(QStringLiteral("aether-control-panel"));
            }
            window->show();
            window->requestActivate();
        },
        Qt::DirectConnection
    );

    engine.loadFromModule("Aether.ControlPanel", "ControlPanelWindow");
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
