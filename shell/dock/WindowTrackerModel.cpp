#include "WindowTrackerModel.h"

#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>
#include <QGuiApplication>
#include <QIcon>
#include <QVariantMap>

#include "PinnedAppMatch.h"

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
        // Connect before walking the current list: a window announced in between is not lost,
        // and trackWindow() ignores the duplicates.
        connect(m_wm, &PlasmaWindowManagement::windowCreated, this, &WindowTrackerModel::trackWindow);
        connect(m_wm, &PlasmaWindowManagement::stackingOrderUuidsChanged, this, &WindowTrackerModel::windowsUpdated);
        connect(m_wm, &PlasmaWindowManagement::removed, this, [this]() {
            beginResetModel();
            m_windows.clear();
            m_tracked.clear();
            endResetModel();
            m_wm->deleteLater();
            m_wm = nullptr;
            Q_EMIT availableChanged();
            Q_EMIT countChanged();
            Q_EMIT windowsUpdated();
        });
        const QList<PlasmaWindow *> existing = m_wm->windows();
        for (PlasmaWindow *w : existing) {
            trackWindow(w);
        }
        Q_EMIT availableChanged();
    });

    m_registry->create(connection);
    m_registry->setup();
}

void WindowTrackerModel::trackWindow(PlasmaWindow *window)
{
    if (!window || m_tracked.contains(window)) {
        return;
    }
    m_tracked.insert(window);

    auto emitChanged = [this, window]() {
        const int idx = m_windows.indexOf(window);
        if (idx >= 0) {
            const QModelIndex mIdx = index(idx);
            Q_EMIT dataChanged(mIdx, mIdx);
            Q_EMIT windowsUpdated();
        }
    };

    connect(window, &PlasmaWindow::titleChanged, this, emitChanged);
    connect(window, &PlasmaWindow::appIdChanged, this, [this, window, emitChanged]() {
        // The application id can arrive after the window: re-evaluate the shell-surface filter.
        if (isShellSurface(window->appId())) {
            hideWindow(window);
        } else if (!window->skipTaskbar()) {
            showWindow(window);
        }
        emitChanged();
    });
    connect(window, &PlasmaWindow::activeChanged, this, emitChanged);
    connect(window, &PlasmaWindow::minimizedChanged, this, emitChanged);
    connect(window, &PlasmaWindow::demandsAttentionChanged, this, emitChanged);
    connect(window, &PlasmaWindow::skipTaskbarChanged, this, [this, window]() {
        if (window->skipTaskbar()) {
            hideWindow(window);
        } else {
            showWindow(window);
        }
    });
    connect(window, &PlasmaWindow::unmapped, this, [this, window]() {
        forgetWindow(window);
    });
    connect(window, &QObject::destroyed, this, [this, window]() {
        forgetWindow(window);
    });

    if (!window->skipTaskbar()) {
        showWindow(window);
    }
}

void WindowTrackerModel::showWindow(PlasmaWindow *window)
{
    if (!window || m_windows.contains(window) || isShellSurface(window->appId())) {
        return;
    }
    const int row = m_windows.size();
    beginInsertRows(QModelIndex(), row, row);
    m_windows.append(window);
    endInsertRows();
    Q_EMIT countChanged();
    Q_EMIT windowsUpdated();
}

void WindowTrackerModel::hideWindow(PlasmaWindow *window)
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

void WindowTrackerModel::forgetWindow(PlasmaWindow *window)
{
    // Disconnect first: unmapped() and destroyed() both arrive for the same window.
    if (!m_tracked.remove(window)) {
        return;
    }
    disconnect(window, nullptr, this, nullptr);
    hideWindow(window);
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
    case IconNameRole: return iconFor(w->appId());
    case IsActiveRole: return w->isActive();
    case IsMinimizedRole: return w->isMinimized();
    case AppNameRole: return nameFor(w);
    case DemandsAttentionRole: return w->isDemandingAttention();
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
        {AppNameRole, "appName"},
        {DemandsAttentionRole, "demandsAttention"},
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

QList<int> WindowTrackerModel::matchingRows(const QString &pinnedId, const QStringList &cmds) const
{
    QList<int> rows;
    for (int i = 0; i < m_windows.size(); ++i) {
        if (windowBelongsToPinnedApp(m_windows.at(i)->appId(), pinnedId, cmds)) {
            rows.append(i);
        }
    }
    return rows;
}

int WindowTrackerModel::topmostRow(const QList<int> &rows) const
{
    if (rows.isEmpty()) {
        return -1;
    }
    if (!m_wm) {
        return rows.first();
    }
    // The stacking order lists the bottom window first: the last match is the one the user saw last.
    const QList<QByteArray> order = m_wm->stackingOrderUuids();
    int best = rows.first();
    int bestPos = -1;
    for (int row : rows) {
        const int pos = order.indexOf(m_windows.at(row)->uuid());
        if (pos > bestPos) {
            bestPos = pos;
            best = row;
        }
    }
    return best;
}

bool WindowTrackerModel::isAppOpen(const QString &pinnedId, const QStringList &cmds) const
{
    return !matchingRows(pinnedId, cmds).isEmpty();
}

bool WindowTrackerModel::activateAppWindow(const QString &pinnedId, const QStringList &cmds)
{
    const QList<int> rows = matchingRows(pinnedId, cmds);
    if (rows.isEmpty()) {
        return false;
    }
    // A click on an application whose window has the focus minimizes that window;
    // otherwise the window of that application the user saw last comes to the front.
    for (int row : rows) {
        PlasmaWindow *w = m_windows.at(row);
        if (w->isActive() && !w->isMinimized()) {
            w->requestToggleMinimized();
            return true;
        }
    }
    m_windows.at(topmostRow(rows))->requestActivate();
    return true;
}

QVariantMap WindowTrackerModel::windowEntry(int row) const
{
    const PlasmaWindow *w = m_windows.at(row);
    const QString appId = w->appId();
    const QString name = nameFor(w);
    return QVariantMap{
        {QStringLiteral("windowIndex"), row},
        {QStringLiteral("uuid"), QString::fromUtf8(w->uuid())},
        {QStringLiteral("title"), w->title().isEmpty() ? name : w->title()},
        {QStringLiteral("appId"), appId},
        {QStringLiteral("appName"), name},
        {QStringLiteral("iconName"), iconFor(appId)},
        {QStringLiteral("isActive"), w->isActive()},
        {QStringLiteral("isMinimized"), w->isMinimized()},
        {QStringLiteral("demandsAttention"), w->isDemandingAttention()},
    };
}

QVariantList WindowTrackerModel::windowsForApp(const QString &pinnedId, const QStringList &cmds) const
{
    QVariantList result;
    for (int row : matchingRows(pinnedId, cmds)) {
        result.append(windowEntry(row));
    }
    return result;
}

QVariantList WindowTrackerModel::unpinnedWindows(const QVariantList &pinnedApps) const
{
    QVariantList result;
    QHash<QString, int> groupOfApp; // lower-case application id -> index in result

    for (int i = 0; i < m_windows.size(); ++i) {
        const PlasmaWindow *w = m_windows.at(i);
        const QString appId = w->appId();

        bool isPinned = false;
        for (const QVariant &v : pinnedApps) {
            const QVariantMap map = v.toMap();
            if (windowBelongsToPinnedApp(appId, map.value(QStringLiteral("id")).toString(),
                                         map.value(QStringLiteral("cmds")).toStringList())) {
                isPinned = true;
                break;
            }
        }
        if (isPinned) {
            continue;
        }

        // Windows without an application id cannot be grouped safely: each keeps its own entry.
        const QString key = appId.toLower();
        if (!key.isEmpty()) {
            if (const auto it = groupOfApp.constFind(key); it != groupOfApp.constEnd()) {
                QVariantMap group = result.at(it.value()).toMap();
                group[QStringLiteral("windowCount")] = group.value(QStringLiteral("windowCount")).toInt() + 1;
                if (w->isActive()) {
                    group[QStringLiteral("isActive")] = true;
                    group[QStringLiteral("windowIndex")] = i;
                    group[QStringLiteral("title")] = w->title();
                }
                if (w->isDemandingAttention()) {
                    group[QStringLiteral("demandsAttention")] = true;
                }
                result[it.value()] = group;
                continue;
            }
            groupOfApp.insert(key, result.size());
        }
        QVariantMap entry = windowEntry(i);
        entry.insert(QStringLiteral("windowCount"), 1);
        result.append(entry);
    }
    return result;
}

bool WindowTrackerModel::isShellSurface(const QString &appId)
{
    // The shell's own surfaces; the Settings and Store applications stay listed like any other.
    static const QStringList shell = {
        QStringLiteral("aether-dock"), QStringLiteral("aether-wallpaper"), QStringLiteral("aether-launcher"),
        QStringLiteral("aether-control-panel"), QStringLiteral("aether-snap-layouts"),
    };
    for (const QString &prefix : shell) {
        if (appId.startsWith(prefix)) {
            return true;
        }
    }
    return false;
}

AppIdentity WindowTrackerModel::identityFor(const QString &appId) const
{
    if (appId.isEmpty()) {
        return {};
    }
    // A cached identity would otherwise outlive an edited or removed .desktop file for the whole session.
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (m_identityCacheAt.isValid() && m_identityCacheAt.secsTo(now) >= 300) {
        m_identityCache.clear();
        m_identities.refresh();
        m_identityCacheAt = now;
    } else if (!m_identityCacheAt.isValid()) {
        m_identityCacheAt = now;
    }
    if (const auto it = m_identityCache.constFind(appId); it != m_identityCache.constEnd()) {
        return it.value();
    }
    const AppIdentity identity = m_identities.lookup(appId);
    // Misses are not cached: the application may be installed later in the session.
    if (!identity.desktopId.isEmpty()) {
        m_identityCache.insert(appId, identity);
    }
    return identity;
}

QString WindowTrackerModel::iconFor(const QString &appId) const
{
    const AppIdentity identity = identityFor(appId);
    if (!identity.iconName.isEmpty()
        && (identity.iconName.startsWith(QLatin1Char('/')) || !QIcon::fromTheme(identity.iconName).isNull())) {
        return identity.iconName;
    }
    return themeIconFromAppId(appId);
}

QString WindowTrackerModel::nameFor(const PlasmaWindow *window) const
{
    const QString appId = window->appId();
    const AppIdentity identity = identityFor(appId);
    if (!identity.name.isEmpty()) {
        return identity.name;
    }
    if (appId.isEmpty()) {
        return window->title();
    }
    // org.example.Foo -> Foo ; steam -> Steam
    QString last = appId.section(QLatin1Char('.'), -1);
    if (!last.isEmpty()) {
        last[0] = last.at(0).toUpper();
    }
    return last;
}

QString WindowTrackerModel::themeIconFromAppId(const QString &appId)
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
    return QStringLiteral("application-x-executable");
}
