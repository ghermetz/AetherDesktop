#pragma once

#include <QAbstractListModel>
#include <QQmlEngine>
#include <QVariantList>

namespace KWayland::Client {
class PlasmaWindow;
class PlasmaWindowManagement;
class Registry;
}

/**
 * @brief Tracks real open Wayland windows via KWin's PlasmaWindowManagement protocol.
 */
class WindowTrackerModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        AppIdRole,
        IconNameRole,
        IsActiveRole,
        IsMinimizedRole
    };
    Q_ENUM(Roles)

    explicit WindowTrackerModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void activateOrMinimize(int row);
    Q_INVOKABLE void activateWindow(int row);
    Q_INVOKABLE void closeWindow(int row);
    Q_INVOKABLE bool isAppOpen(const QString &pinnedId, const QStringList &cmds) const;
    Q_INVOKABLE bool activateAppWindow(const QString &pinnedId, const QStringList &cmds);
    Q_INVOKABLE QVariantList windowsForApp(const QString &pinnedId, const QStringList &cmds) const;
    Q_INVOKABLE QVariantList unpinnedWindows(const QVariantList &pinnedApps) const;

Q_SIGNALS:
    void countChanged();
    void windowsUpdated();

private:
    void initWayland();
    void addWindow(KWayland::Client::PlasmaWindow *window);
    void removeWindow(KWayland::Client::PlasmaWindow *window);
    int findMatchingWindow(const QString &pinnedId, const QStringList &cmds) const;
    static QString resolveIconFromAppId(const QString &appId);

    KWayland::Client::Registry *m_registry = nullptr;
    KWayland::Client::PlasmaWindowManagement *m_wm = nullptr;
    QList<KWayland::Client::PlasmaWindow *> m_windows;
};
