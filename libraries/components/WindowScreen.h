#pragma once
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QGuiApplication>
#include <QPointer>
#include <QScreen>
#include <QString>
#include <QStringList>
#include <QWindow>

/**
 * @brief Decides on which screen an on-demand window of the shell opens.
 *
 * The dock has a bar on every screen, and a layer-shell surface that names no screen goes to the
 * primary one: the dock passes the screen of the bar that was clicked as `--screen <name>`. Without
 * the argument — the keyboard shortcuts start the window through its desktop entry — the screen is
 * the one KWin reports as active: the one of the active window, or the one under the pointer. A name
 * that matches no screen and a compositor that does not answer leave the choice to the compositor.
 */
inline QString screenNameFromArguments(const QStringList &arguments)
{
    // Any position: the arguments come with or without the program in first place.
    const int option = arguments.indexOf(QStringLiteral("--screen"));
    if (option < 0 || option + 1 >= arguments.size()) {
        return {};
    }
    return arguments.at(option + 1);
}

/** @brief The arguments that open a window on the screen @p screenName names; none without a name. */
inline QStringList screenArguments(const QString &screenName)
{
    if (screenName.isEmpty()) {
        return {};
    }
    return {QStringLiteral("--screen"), screenName};
}

/** @brief The name KWin gives to the screen a window is shown on; none without a screen. */
inline QString screenNameOf(const QWindow *window)
{
    const QScreen *screen = window ? window->screen() : nullptr;
    return screen ? screen->name() : QString();
}

/**
 * @brief Whether one of the running instances of a utility is shown on the screen @p screenName names.
 *
 * @p commandLines are the lines `pgrep -a` lists: the process id, the executable, the arguments. An
 * instance names its screen only when a bar started it. One started by a keyboard shortcut opened on
 * the active screen and names none: it counts for every screen, so that the bar facing it closes it
 * instead of starting a second instance beside it. Without a screen name every instance counts.
 */
inline bool utilityRunsOnScreen(const QStringList &commandLines, const QString &screenName)
{
    if (screenName.isEmpty()) {
        return !commandLines.isEmpty();
    }
    for (const QString &line : commandLines) {
        const QString instanceScreen = screenNameFromArguments(line.split(QLatin1Char(' ')));
        if (instanceScreen.isEmpty() || instanceScreen == screenName) {
            return true;
        }
    }
    return false;
}

inline QScreen *screenNamed(const QString &name)
{
    if (name.isEmpty()) {
        return nullptr;
    }
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        if (screen->name() == name) {
            return screen;
        }
    }
    return nullptr;
}

/** @brief The name of the screen a window opens on: the one its arguments name, else the active one. */
inline QString screenNameForShellWindow(const QStringList &arguments, const QString &activeOutputName)
{
    const QString named = screenNameFromArguments(arguments);
    return named.isEmpty() ? activeOutputName : named;
}

/** @brief The screen a window opens on: the one its arguments name, else @p activeOutputName; none
 * when neither names a screen. */
inline QScreen *screenForShellWindow(const QStringList &arguments, const QString &activeOutputName)
{
    return screenNamed(screenNameForShellWindow(arguments, activeOutputName));
}

/** @brief Asks KWin for the name of the active screen; none when KWin does not answer. */
inline QString kwinActiveOutputName()
{
    // A message instead of a QDBusInterface: the interface asks KWin for its introspection first,
    // without a time limit. Here one unanswered request costs 300 ms, then KWin has no say.
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"),
        QStringLiteral("org.kde.KWin"), QStringLiteral("activeOutputName"));
    const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 300);
    return reply.isValid() ? reply.value() : QString();
}

inline QScreen *screenForShellWindow(const QStringList &arguments)
{
    return screenForShellWindow(arguments, kwinActiveOutputName());
}
