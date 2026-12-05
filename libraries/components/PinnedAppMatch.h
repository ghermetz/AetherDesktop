#pragma once
#include <QString>
#include <QStringList>

/**
 * @brief Tells whether a window is shown under a pinned entry of the dock.
 *
 * A pinned entry comes from an application (identifier ending in ".desktop", and commands to start it)
 * or from a running window that the user pinned (identifier = the window's application id, no suffix).
 * The application id of a window belongs to the entry when it is equal to the entry's identifier, or to
 * the name of one of its commands, or when one only adds reversed-domain prefixes to the other
 * (org.kde.dolphin for dolphin, app.zen_browser.zen for zen). Containment is not enough: "org.kde" is not
 * an application, and every KDE application would hide under the same entry.
 */
inline QString pinnedAppKey(const QString &id)
{
    QString key = id.toLower();
    if (key.endsWith(QStringLiteral(".desktop"))) {
        key.chop(8);
    }
    return key;
}

inline bool appIdMatchesKey(const QString &appId, const QString &key)
{
    const QString id = appId.toLower();
    if (id.isEmpty() || key.isEmpty()) {
        return false;
    }
    return id == key || id.endsWith(QLatin1Char('.') + key) || key.endsWith(QLatin1Char('.') + id);
}

inline bool windowBelongsToPinnedApp(const QString &appId, const QString &pinnedId, const QStringList &cmds)
{
    if (appIdMatchesKey(appId, pinnedAppKey(pinnedId))) {
        return true;
    }
    for (const QString &cmd : cmds) {
        const QString name = cmd.section(QLatin1Char('/'), -1).toLower();
        if (!name.isEmpty() && name != QStringLiteral("flatpak") && appIdMatchesKey(appId, name)) {
            return true;
        }
    }
    return false;
}
