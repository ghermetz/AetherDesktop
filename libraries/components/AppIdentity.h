#pragma once

#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QtGlobal>

/**
 * @brief Name and icon of the application that owns a window, read from its .desktop file.
 *
 * A Wayland window only carries an application id. It usually equals the .desktop file name
 * (org.kde.konsole, com.heroicgameslauncher.hgl), but XWayland and Chromium-based applications
 * often only match through StartupWMClass (steam, chrome-<id>-Default). The index holds both
 * keys, in lower case, so that the taskbar shows the real application name and icon instead of
 * the raw identifier or a generic icon.
 */
struct AppIdentity
{
    QString desktopId;  ///< file name of the .desktop entry, empty when nothing matched
    QString name;       ///< localized Name (fr first), empty when nothing matched
    QString iconName;   ///< Icon= value (theme name or absolute path), empty when nothing matched
};

class Q_DECL_EXPORT AppIdentityIndex
{
public:
    /// Directories searched, in priority order (user first). Empty: standard XDG + Flatpak exports.
    explicit AppIdentityIndex(const QStringList &searchDirs = {});

    /// Looks up a window's application id. Rebuilds the index (at most every 10 s) on a miss,
    /// so that applications installed while the session runs are found.
    AppIdentity lookup(const QString &appId);

    /// Parses one .desktop file; returns an empty identity for hidden or non-application entries.
    static AppIdentity parseDesktopFile(const QString &filePath, QString *startupWmClass = nullptr);

    /// Rereads every .desktop file now: picks up entries edited or removed since the last build.
    void refresh();

    static QStringList defaultSearchDirs();

private:
    void rebuild();

    QStringList m_dirs;
    QHash<QString, AppIdentity> m_byId;
    QHash<QString, AppIdentity> m_byWmClass;
    QDateTime m_builtAt;
};
