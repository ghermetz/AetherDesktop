#include <QGuiApplication>
#include <QHash>
#include <QQmlApplicationEngine>

#include "AetherQmlPaths.h"
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickWindow>
#include <QScreen>
#include <LayerShellQt/Window>

#include "ThemeIconProvider.h"
#include "WindowThumbnailProvider.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-dock"));
    // Lets Wayland report a real app_id: KWin and the portals can then associate the window
    // with its .desktop file (icon in switchers, window rules, portal registration).
    app.setDesktopFileName(QStringLiteral("aether-dock"));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    const bool reserveSpace = app.arguments().contains(QStringLiteral("--exclusive"));
    const bool startAsPill = app.arguments().contains(QStringLiteral("--pill"));
    const bool useDistroLogo = app.arguments().contains(QStringLiteral("--distro-logo"));

    QQmlApplicationEngine engine;
    addAetherQmlImportPath(engine, QStringLiteral("Aether.Dock"));
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider());
    engine.addImageProvider(QStringLiteral("winthumb"), new WindowThumbnailProvider());
    engine.rootContext()->setContextProperty(QStringLiteral("initialReserveSpace"), reserveSpace);
    engine.rootContext()->setContextProperty(QStringLiteral("initialFullWidth"), !startAsPill);
    engine.rootContext()->setContextProperty(QStringLiteral("initialUseDistroLogo"), useDistroLogo);

    QQmlComponent comp(&engine);
    comp.loadFromModule("Aether.Dock", "DockWindow");
    if (comp.isError()) {
        qWarning() << comp.errors();
        return -1;
    }

    QHash<QScreen *, QQuickWindow *> docks;

    auto createForScreen = [&](QScreen *screen) {
        if (!screen || docks.contains(screen)) {
            return;
        }
        auto *window = qobject_cast<QQuickWindow *>(comp.create());
        if (!window) {
            return;
        }
        window->setScreen(screen);
        window->setGeometry(screen->geometry().x(), screen->geometry().y() + screen->geometry().height() - 62,
                            screen->geometry().width() - 16, 56);
        if (auto *layerWindow = LayerShellQt::Window::get(window)) {
            layerWindow->setLayer(LayerShellQt::Window::LayerTop);
            layerWindow->setExclusiveEdge(LayerShellQt::Window::AnchorBottom);
            layerWindow->setScreen(screen);
            if (startAsPill) {
                layerWindow->setAnchors(LayerShellQt::Window::AnchorBottom);
                layerWindow->setMargins(QMargins(0, 0, 0, 10));
                layerWindow->setExclusiveZone(reserveSpace ? 76 : 0);
            } else {
                layerWindow->setAnchors(LayerShellQt::Window::Anchors(
                    LayerShellQt::Window::AnchorBottom
                    | LayerShellQt::Window::AnchorLeft
                    | LayerShellQt::Window::AnchorRight));
                layerWindow->setMargins(QMargins(8, 0, 8, 6));
                layerWindow->setExclusiveZone(reserveSpace ? 62 : 0);
                window->setWidth(screen->geometry().width() - 16);
                window->setHeight(56);
            }
            layerWindow->setKeyboardInteractivity(
                LayerShellQt::Window::KeyboardInteractivityNone);
            layerWindow->setScope(QStringLiteral("aether-dock"));
        }
        window->show();
        docks.insert(screen, window);
    };

    for (QScreen *screen : QGuiApplication::screens()) {
        createForScreen(screen);
    }

    QObject::connect(&app, &QGuiApplication::screenAdded, &app, createForScreen);
    QObject::connect(&app, &QGuiApplication::screenRemoved, &app, [&](QScreen *screen) {
        if (auto *win = docks.take(screen)) {
            win->close();
            win->deleteLater();
        }
    });

    return app.exec();
}
