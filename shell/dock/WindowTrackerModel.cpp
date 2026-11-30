#include "WindowTrackerModel.h"

#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>
#include <QGuiApplication>
#include <QIcon>
#include <QVariantMap>

using namespace KWayland::Client;

WindowTrackerModel::WindowTrackerModel(QObject *parent)
    : QAbstractListModel(parent)
{
    initWayland();
}

void WindowTrackerModel::initWayland()
{
    if (!QGuiApplication::platformName().contains(QStringLiteral("wayland"))) {
        return;
    }

    auto *connection = ConnectionThread::fromApplication(this);
    if (!connection) {
        return;
    }

    m_registry = new Registry(this);
    connect(m_registry, &Registry::plasmaWindowManagementAnnounced, this,
            [this](quint32 name, quint32 version) {
        if (m_wm) {
            return;
        }
        m_wm = m_registry->createPlasmaWindowManagement(name, version, this);
        if (!m_wm) {
            return;
        }
        for (PlasmaWindow *w : m_wm->windows()) {
            addWindow(w);
        }
        connect(m_wm, &PlasmaWindowManagement::windowCreated, this, &WindowTrackerModel::addWindow);
    });

    m_registry->create(connection);
    m_registry->setup();
}

void WindowTrackerModel::addWindow(PlasmaWindow *window)
{
    if (!window || m_windows.contains(window)) {
        return;
    }
    if (window->skipTaskbar()) {
        return;
    }

    const int row = m_windows.size();
    beginInsertRows(QModelIndex(), row, row);
    m_windows.append(window);
    endInsertRows();
    Q_EMIT countChanged();
    Q_EMIT windowsUpdated();

    auto emitChanged = [this, window]() {
        const int idx = m_windows.indexOf(window);
        if (idx >= 0) {
            const QModelIndex mIdx = index(idx);
            Q_EMIT dataChanged(mIdx, mIdx);
            Q_EMIT windowsUpdated();
        }
    };

    connect(window, &PlasmaWindow::titleChanged, this, emitChanged);
    connect(window, &PlasmaWindow::appIdChanged, this, emitChanged);
    connect(window, &PlasmaWindow::activeChanged, this, emitChanged);
    connect(window, &PlasmaWindow::minimizedChanged, this, emitChanged);
    connect(window, &PlasmaWindow::skipTaskbarChanged, this, [this, window]() {
        if (window->skipTaskbar()) {
            removeWindow(window);
        }
    });
    connect(window, &PlasmaWindow::unmapped, this, [this, window]() {
        removeWindow(window);
    });
    connect(window, &QObject::destroyed, this, [this, window]() {
        removeWindow(window);
    });
}

void WindowTrackerModel::removeWindow(PlasmaWindow *window)
{
    const int idx = m_windows.indexOf(window);
    if (idx < 0) {
        return;
    }
    beginRemoveRows(QModelIndex(), idx, idx);
    m_windows.removeAt(idx);
    endRemoveRows();
    Q_EMIT countChanged();
    Q_EMIT windowsUpdated();
}

int WindowTrackerModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_windows.size();
}

QVariant WindowTrackerModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_windows.size()) {
        return {};
    }
    const PlasmaWindow *w = m_windows.at(index.row());
    switch (role) {
    case TitleRole: return w->title();
    case AppIdRole: return w->appId();
    case IconNameRole: return resolveIconFromAppId(w->appId());
    case IsActiveRole: return w->isActive();
    case IsMinimizedRole: return w->isMinimized();
    default: return {};
    }
}

QHash<int, QByteArray> WindowTrackerModel::roleNames() const
{
    return {
        {TitleRole, "title"},
        {AppIdRole, "appId"},
        {IconNameRole, "iconName"},
        {IsActiveRole, "isActive"},
        {IsMinimizedRole, "isMinimized"},
    };
}

void WindowTrackerModel::activateOrMinimize(int row)
{
    if (row < 0 || row >= m_windows.size()) {
        return;
    }
    PlasmaWindow *w = m_windows.at(row);
    if (w->isActive() && !w->isMinimized()) {
        w->requestToggleMinimized();
    } else {
        w->requestActivate();
    }
}

void WindowTrackerModel::activateWindow(int row)
{
    if (row < 0 || row >= m_windows.size()) {
        return;
    }
    m_windows.at(row)->requestActivate();
}

void WindowTrackerModel::closeWindow(int row)
{
    if (row < 0 || row >= m_windows.size()) {
        return;
    }
    m_windows.at(row)->requestClose();
}

static bool windowMatchesApp(const PlasmaWindow *w, const QString &pinnedId, const QStringList &cmds)
{
    const QString winAppId = w->appId().toLower();
    if (winAppId.isEmpty()) return false;
    QString basePinned = pinnedId.toLower();
    if (basePinned.endsWith(QStringLiteral(".desktop"))) {
        basePinned.chop(8);
    }
    if (!basePinned.isEmpty() && (winAppId == basePinned || winAppId.contains(basePinned) || basePinned.contains(winAppId))) {
        return true;
    }
    for (const QString &cmd : cmds) {
        const QString c = cmd.section(QLatin1Char('/'), -1).toLower();
        if (!c.isEmpty() && c != QStringLiteral("flatpak")
            && (winAppId == c || winAppId.contains(c) || c.contains(winAppId))) {
            return true;
        }
    }
    return false;
}

int WindowTrackerModel::findMatchingWindow(const QString &pinnedId, const QStringList &cmds) const
{
    for (int i = 0; i < m_windows.size(); ++i) {
        if (windowMatchesApp(m_windows.at(i), pinnedId, cmds)) {
            return i;
        }
    }
    return -1;
}

QVariantList WindowTrackerModel::windowsForApp(const QString &pinnedId, const QStringList &cmds) const
{
    QVariantList result;
    for (int i = 0; i < m_windows.size(); ++i) {
        const PlasmaWindow *w = m_windows.at(i);
        if (windowMatchesApp(w, pinnedId, cmds)) {
            result.append(QVariantMap{
                {QStringLiteral("windowIndex"), i},
                {QStringLiteral("uuid"), QString::fromUtf8(w->uuid())},
                {QStringLiteral("title"), w->title().isEmpty() ? w->appId() : w->title()},
                {QStringLiteral("appId"), w->appId()},
                {QStringLiteral("iconName"), resolveIconFromAppId(w->appId())},
                {QStringLiteral("isActive"), w->isActive()},
                {QStringLiteral("isMinimized"), w->isMinimized()}
            });
        }
    }
    return result;
}

bool WindowTrackerModel::isAppOpen(const QString &pinnedId, const QStringList &cmds) const
{
    return findMatchingWindow(pinnedId, cmds) >= 0;
}

bool WindowTrackerModel::activateAppWindow(const QString &pinnedId, const QStringList &cmds)
{
    const int idx = findMatchingWindow(pinnedId, cmds);
    if (idx < 0) {
        return false;
    }
    activateOrMinimize(idx);
    return true;
}

QVariantList WindowTrackerModel::unpinnedWindows(const QVariantList &pinnedApps) const
{
    QVariantList result;
    for (int i = 0; i < m_windows.size(); ++i) {
        const PlasmaWindow *w = m_windows.at(i);
        const QString appId = w->appId();
        if (appId.startsWith(QStringLiteral("aether-dock"))
            || appId.startsWith(QStringLiteral("aether-wallpaper"))
            || appId.startsWith(QStringLiteral("aether-launcher"))
            || appId.startsWith(QStringLiteral("aether-control-panel"))
            || appId.startsWith(QStringLiteral("aether-snap-layouts"))) {
            continue;
        }

        bool isPinned = false;
        const QString lowerAppId = appId.toLower();
        for (const QVariant &v : pinnedApps) {
            const QVariantMap map = v.toMap();
            const QString pid = map.value(QStringLiteral("id")).toString().section(QLatin1Char('.'), 0, -2).toLower();
            const QStringList cmds = map.value(QStringLiteral("cmds")).toStringList();
            if (!pid.isEmpty() && (lowerAppId == pid || lowerAppId.contains(pid) || pid.contains(lowerAppId))) {
                isPinned = true;
                break;
            }
            for (const QString &cmd : cmds) {
                const QString c = cmd.toLower();
                if (!c.isEmpty() && (lowerAppId == c || lowerAppId.contains(c) || c.contains(lowerAppId))) {
                    isPinned = true;
                    break;
                }
            }
            if (isPinned) break;
        }

        if (!isPinned) {
            result.append(QVariantMap{
                {QStringLiteral("windowIndex"), i},
                {QStringLiteral("uuid"), QString::fromUtf8(w->uuid())},
                {QStringLiteral("title"), w->title()},
                {QStringLiteral("appId"), appId},
                {QStringLiteral("iconName"), resolveIconFromAppId(appId)},
                {QStringLiteral("isActive"), w->isActive()},
                {QStringLiteral("isMinimized"), w->isMinimized()}
            });
        }
    }
    return result;
}

QString WindowTrackerModel::resolveIconFromAppId(const QString &appId)
{
    if (appId.isEmpty()) {
        return QStringLiteral("application-x-executable");
    }
    if (!QIcon::fromTheme(appId).isNull()) {
        return appId;
    }
    const QString lower = appId.toLower();
    if (!QIcon::fromTheme(lower).isNull()) {
        return lower;
    }
    // Try last segment for reverse-DNS appIds (e.g. app.zen_browser.zen -> zen)
    const QString lastPart = lower.section(QLatin1Char('.'), -1);
    if (!lastPart.isEmpty() && !QIcon::fromTheme(lastPart).isNull()) {
        return lastPart;
    }
    if (lower.contains(QStringLiteral("zen"))) {
        if (!QIcon::fromTheme(QStringLiteral("zen-browser")).isNull()) return QStringLiteral("zen-browser");
        if (!QIcon::fromTheme(QStringLiteral("app.zen_browser.zen")).isNull()) return QStringLiteral("app.zen_browser.zen");
    }
    return appId;
}
