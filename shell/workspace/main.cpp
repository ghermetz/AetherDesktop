#include <QGuiApplication>
#include <QHash>
#include <QQmlApplicationEngine>

#include "AetherQmlPaths.h"
#include "ThemeIconProvider.h"
#include <QQmlComponent>
#include <QQuickWindow>
#include <QScreen>
#include <LayerShellQt/Window>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("aether-wallpaper"));
    // Lets Wayland report a real app_id: KWin and the portals can then associate the window
    // with its .desktop file (icon in switchers, window rules, portal registration).
    app.setDesktopFileName(QStringLiteral("aether-wallpaper"));
    app.setOrganizationName(QStringLiteral("AetherDesktop"));

    QQmlApplicationEngine engine;
    addAetherQmlImportPath(engine, QStringLiteral("Aether.Wallpaper"));
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider());

    QQmlComponent comp(&engine);
    comp.loadFromModule("Aether.Wallpaper", "WallpaperWindow");
    if (comp.isError()) {
        qWarning() << comp.errors();
        return -1;
    }

    QHash<QScreen *, QQuickWindow *> windows;

    auto createForScreen = [&](QScreen *screen) {
        if (!screen || windows.contains(screen)) {
            return;
        }
        auto *window = qobject_cast<QQuickWindow *>(comp.create());
        if (!window) {
            return;
        }
        window->setProperty("showIcons", screen == QGuiApplication::primaryScreen());
        window->setScreen(screen);
        window->setGeometry(screen->geometry());
        if (auto *layerWindow = LayerShellQt::Window::get(window)) {
            layerWindow->setLayer(LayerShellQt::Window::LayerBackground);
            layerWindow->setAnchors(LayerShellQt::Window::Anchors(
                LayerShellQt::Window::AnchorTop
                | LayerShellQt::Window::AnchorBottom
                | LayerShellQt::Window::AnchorLeft
                | LayerShellQt::Window::AnchorRight));
            layerWindow->setExclusiveZone(-1);
            layerWindow->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
            layerWindow->setScope(QStringLiteral("aether-wallpaper"));
            layerWindow->setScreen(screen);
        }
        window->show();
        windows.insert(screen, window);
    };

    for (QScreen *screen : QGuiApplication::screens()) {
        createForScreen(screen);
    }

    QObject::connect(&app, &QGuiApplication::screenAdded, &app, createForScreen);
    QObject::connect(&app, &QGuiApplication::screenRemoved, &app, [&](QScreen *screen) {
        if (auto *win = windows.take(screen)) {
            win->close();
            win->deleteLater();
        }
    });

    return app.exec();
}
