#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "AetherQmlPaths.h"
#include <QQuickWindow>
#include <LayerShellQt/Window>

#include "AetherSettings.h"
#include "LauncherPlacement.h"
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
    // The menu opens next to the dock as it is configured now (pill or full-width bar, top or bottom).
    AetherSettings settings;
    const LauncherPlacement placement = launcherPlacementFor(
        settings.dockFullWidth(), settings.dockPosition(), settings.dockHeight(), settings.dockSideMargin());
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [screen, placement](QObject *obj, const QUrl &) {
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
                LayerShellQt::Window::Anchors anchors(placement.atTop ? LayerShellQt::Window::AnchorTop
                                                                      : LayerShellQt::Window::AnchorBottom);
                if (!placement.centeredHoriz) {
                    anchors |= LayerShellQt::Window::AnchorLeft;
                }
                layerWindow->setAnchors(anchors);
                layerWindow->setMargins(QMargins(placement.leftMargin, placement.atTop ? placement.verticalMargin : 0,
                                                 0, placement.atTop ? 0 : placement.verticalMargin));
                // -1: placed from the screen edge, whatever the dock reserves (with 0 the dock's reserved area was
                // added to the margin, and the menu floated far above the dock).
                layerWindow->setExclusiveZone(-1);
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
