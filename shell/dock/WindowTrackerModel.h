#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QQmlEngine>
#include <QSet>
#include <QVariantList>

#include "AppIdentity.h"

namespace KWayland::Client {
class PlasmaWindow;
class PlasmaWindowManagement;
class Registry;
}

/**
 * @brief Tracks real open Wayland windows via KWin's PlasmaWindowManagement protocol.
 *
 * Every window announced by KWin is followed, including the ones that existed before the dock
 * started (KWin replays them when the global is bound) and the ones that ask to be skipped by the
 * taskbar: those are listed again as soon as they drop that state (splash screens that turn into
 * the main window, Steam, Electron applications). Windows of every screen and virtual desktop are
 * listed; activating one lets KWin switch to its desktop.
 */
class WindowTrackerModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(bool available READ isAvailable NOTIFY availableChanged)

public:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        AppIdRole,
        IconNameRole,
        IsActiveRole,
        IsMinimizedRole,
        AppNameRole,
        DemandsAttentionRole
    };
    Q_ENUM(Roles)

    explicit WindowTrackerModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool isAvailable() const { return m_wm != nullptr; }

    Q_INVOKABLE void activateOrMinimize(int row);
    Q_INVOKABLE void activateWindow(int row);
    Q_INVOKABLE void closeWindow(int row);
    Q_INVOKABLE bool isAppOpen(const QString &pinnedId, const QStringList &cmds) const;
    Q_INVOKABLE bool activateAppWindow(const QString &pinnedId, const QStringList &cmds);
    Q_INVOKABLE QVariantList windowsForApp(const QString &pinnedId, const QStringList &cmds) const;
    /// One entry per application (grouped by application id) for the windows that no pinned entry claims.
    Q_INVOKABLE QVariantList unpinnedWindows(const QVariantList &pinnedApps) const;

Q_SIGNALS:
    void countChanged();
    void windowsUpdated();
    void availableChanged();

private:
    void initWayland();
    void trackWindow(KWayland::Client::PlasmaWindow *window);
    void showWindow(KWayland::Client::PlasmaWindow *window);
    void hideWindow(KWayland::Client::PlasmaWindow *window);
    void forgetWindow(KWayland::Client::PlasmaWindow *window);
    QList<int> matchingRows(const QString &pinnedId, const QStringList &cmds) const;
    int topmostRow(const QList<int> &rows) const;
    QVariantMap windowEntry(int row) const;
    AppIdentity identityFor(const QString &appId) const;
    QString iconFor(const QString &appId) const;
    QString nameFor(const KWayland::Client::PlasmaWindow *window) const;
    static bool isShellSurface(const QString &appId);
    static QString themeIconFromAppId(const QString &appId);

    KWayland::Client::Registry *m_registry = nullptr;
    KWayland::Client::PlasmaWindowManagement *m_wm = nullptr;
    QList<KWayland::Client::PlasmaWindow *> m_windows; ///< shown in the taskbar, in creation order
    QSet<KWayland::Client::PlasmaWindow *> m_tracked;  ///< every window followed, shown or not
    mutable AppIdentityIndex m_identities;
    mutable QHash<QString, AppIdentity> m_identityCache;
    mutable QDateTime m_identityCacheAt;
};
