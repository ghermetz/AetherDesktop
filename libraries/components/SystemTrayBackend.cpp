#include "SystemTrayBackend.h"
#include "NetworkConfig.h"
#include "AppIdentity.h"
#include "SystemEventMonitor.h"
#include "TrayIconPixmap.h"

#include <QBuffer>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusError>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QVariantMap>

#include <algorithm>

SystemTrayBackend::SystemTrayBackend(QObject *parent)
    : QObject(parent)
{
    const QString cfgRoot = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    m_notifPath = QDir(cfgRoot).filePath(QStringLiteral("aether/notifications.json"));
    const QString notifDir = QFileInfo(m_notifPath).absolutePath();
    QDir().mkpath(notifDir);
    loadNotifications();

    // Always watch the parent directory so atomic QSaveFile renames are detected reliably.
    m_notifWatcher.addPath(notifDir);
    if (QFileInfo::exists(m_notifPath)) {
        m_notifWatcher.addPath(m_notifPath);
    }
    connect(&m_notifWatcher, &QFileSystemWatcher::fileChanged, this, [this]() {
        loadNotifications();
        if (QFileInfo::exists(m_notifPath) && !m_notifWatcher.files().contains(m_notifPath)) {
            m_notifWatcher.addPath(m_notifPath);
        }
    });
    connect(&m_notifWatcher, &QFileSystemWatcher::directoryChanged, this, [this]() {
        if (QFileInfo::exists(m_notifPath)) {
            loadNotifications();
            if (!m_notifWatcher.files().contains(m_notifPath)) {
                m_notifWatcher.addPath(m_notifPath);
            }
        }
    });

    refreshNetwork();
    refreshAudio();
    refreshMedia();
    refreshBluetooth();
}

QString SystemTrayBackend::networkType() const { return m_networkType; }
QString SystemTrayBackend::networkIcon() const { return m_networkIcon; }
QString SystemTrayBackend::networkLabel() const { return m_networkLabel; }
bool SystemTrayBackend::wifiEnabled() const { return m_wifiEnabled; }
QVariantList SystemTrayBackend::wifiNetworks() const { return m_wifiNetworks; }

QVariantList SystemTrayBackend::audioSinks() const { return m_audioSinks; }
QVariantList SystemTrayBackend::audioSources() const { return m_audioSources; }
int SystemTrayBackend::defaultVolume() const { return m_defaultVolume; }
bool SystemTrayBackend::defaultMuted() const { return m_defaultMuted; }

bool SystemTrayBackend::mediaAvailable() const { return m_mediaAvailable; }
QString SystemTrayBackend::mediaPlayer() const { return m_mediaPlayer; }
QString SystemTrayBackend::mediaTitle() const { return m_mediaTitle; }
QString SystemTrayBackend::mediaArtist() const { return m_mediaArtist; }
bool SystemTrayBackend::mediaPlaying() const { return m_mediaPlaying; }

void SystemTrayBackend::refreshNetwork()
{
    if (QStandardPaths::findExecutable(QStringLiteral("nmcli")).isEmpty()) {
        return;
    }

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        QString newType = QStringLiteral("offline");
        QString newIcon = QStringLiteral("network-offline-symbolic");
        QString newLabel = tr("Hors ligne");

        const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            const QStringList cols = line.split(QLatin1Char(':'));
            if (cols.size() < 3) continue;
            const QString type = cols.at(0);
            const QString state = cols.at(1);
            const QString conn = cols.at(2);
            if (state == QStringLiteral("connected")) {
                if (type == QStringLiteral("ethernet")) {
                    newType = QStringLiteral("wired");
                    newIcon = QStringLiteral("network-wired-symbolic");
                    newLabel = tr("Câblé (%1)").arg(conn);
                    break;
                } else if (type == QStringLiteral("wifi") && newType == QStringLiteral("offline")) {
                    newType = QStringLiteral("wifi");
                    newIcon = QStringLiteral("network-wireless-signal-excellent-symbolic");
                    newLabel = tr("Wi-Fi (%1)").arg(conn);
                }
            }
        }

        if (m_networkType != newType || m_networkIcon != newIcon || m_networkLabel != newLabel) {
            m_networkType = newType;
            m_networkIcon = newIcon;
            m_networkLabel = newLabel;
            Q_EMIT networkChanged();
        }
    });
    proc->start(QStringLiteral("nmcli"), {QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("TYPE,STATE,CONNECTION"), QStringLiteral("dev")});

    auto *radioProc = new QProcess(this);
    connect(radioProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, radioProc](int, QProcess::ExitStatus) {
        const QString out = QString::fromUtf8(radioProc->readAllStandardOutput()).trimmed();
        radioProc->deleteLater();
        const bool enabled = (out == QStringLiteral("enabled"));
        if (m_wifiEnabled != enabled) {
            m_wifiEnabled = enabled;
            Q_EMIT wifiEnabledChanged();
        }
    });
    radioProc->start(QStringLiteral("nmcli"), {QStringLiteral("radio"), QStringLiteral("wifi")});
}

void SystemTrayBackend::scanWifi()
{
    if (QStandardPaths::findExecutable(QStringLiteral("nmcli")).isEmpty()) {
        return;
    }

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        // nmcli escapes a colon inside a name as "\:", so the line is split by the terse reader, not on every colon.
        QVariantList raw;
        for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QStringList cols = splitNmcliTerse(line);
            if (cols.size() < 4) continue;
            const QString ssid = cols.at(1).trimmed();
            if (ssid.isEmpty()) continue;
            raw.append(QVariantMap{
                {QStringLiteral("active"), cols.at(0) == QStringLiteral("yes")},
                {QStringLiteral("ssid"), ssid},
                {QStringLiteral("signal"), cols.at(2).toInt()},
                {QStringLiteral("security"), cols.at(3).isEmpty() ? tr("Ouvert") : cols.at(3)}
            });
        }
        m_wifiNetworks = collapseWifiNetworks(raw, 30);
        Q_EMIT wifiNetworksChanged();
    });
    proc->start(QStringLiteral("nmcli"), {QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("ACTIVE,SSID,SIGNAL,SECURITY"), QStringLiteral("dev"), QStringLiteral("wifi"), QStringLiteral("list")});
}

void SystemTrayBackend::setWifiEnabled(bool enabled)
{
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        proc->deleteLater();
        refreshNetwork();
        scanWifi();
    });
    proc->start(QStringLiteral("nmcli"), {QStringLiteral("radio"), QStringLiteral("wifi"), enabled ? QStringLiteral("on") : QStringLiteral("off")});
}

void SystemTrayBackend::connectWifi(const QString &ssid)
{
    if (ssid.trimmed().isEmpty()) return;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        proc->deleteLater();
        refreshNetwork();
        scanWifi();
    });
    proc->start(QStringLiteral("nmcli"), {QStringLiteral("dev"), QStringLiteral("wifi"), QStringLiteral("connect"), ssid});
}

void SystemTrayBackend::refreshAudio()
{
    if (QStandardPaths::findExecutable(QStringLiteral("wpctl")).isEmpty()) {
        return;
    }

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        QVariantList sinks;
        QVariantList sources;
        int defVol = m_defaultVolume;
        bool defMuted = m_defaultMuted;
        parseWpctlAudio(out, sinks, sources, defVol, defMuted);

        m_audioSinks = sinks;
        m_audioSources = sources;
        m_defaultVolume = defVol;
        m_defaultMuted = defMuted;
        Q_EMIT audioChanged();
    });
    proc->start(QStringLiteral("wpctl"), {QStringLiteral("status")});
}

void SystemTrayBackend::setDefaultAudioDevice(int deviceId)
{
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        proc->deleteLater();
        refreshAudio();
    });
    proc->start(QStringLiteral("wpctl"), {QStringLiteral("set-default"), QString::number(deviceId)});
}

void SystemTrayBackend::setDeviceVolume(int deviceId, int percent)
{
    const int clamped = qBound(0, percent, 100);
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        proc->deleteLater();
        refreshAudio();
    });
    proc->start(QStringLiteral("wpctl"), {QStringLiteral("set-volume"), QString::number(deviceId), QString::number(clamped / 100.0, 'f', 2)});
}

void SystemTrayBackend::toggleDeviceMute(int deviceId)
{
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        proc->deleteLater();
        refreshAudio();
    });
    proc->start(QStringLiteral("wpctl"), {QStringLiteral("set-mute"), QString::number(deviceId), QStringLiteral("toggle")});
}

void SystemTrayBackend::parseWpctlAudio(const QString &output,
                                        QVariantList &sinksOut,
                                        QVariantList &sourcesOut,
                                        int &defaultVolOut,
                                        bool &defaultMutedOut)
{
    enum Section { None, Sinks, Sources };
    Section sec = None;

    static const QRegularExpression re(
        QStringLiteral("^[^0-9*]*(\\*?)\\s*(\\d+)\\.\\s+(.+?)\\s+\\[vol:\\s*([0-9.]+)(\\s+MUTED)?\\]\\s*$"));

    const QStringList lines = output.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (line.contains(QStringLiteral("Sinks:"))) {
            sec = Sinks;
            continue;
        }
        if (line.contains(QStringLiteral("Sources:"))) {
            sec = Sources;
            continue;
        }
        if (line.contains(QStringLiteral("Filters:")) || line.contains(QStringLiteral("Streams:")) || line.startsWith(QStringLiteral("Video"))) {
            sec = None;
            continue;
        }
        if (sec == None) continue;

        const QRegularExpressionMatch m = re.match(line);
        if (!m.hasMatch()) continue;

        const bool isDefault = !m.captured(1).isEmpty();
        const int id = m.captured(2).toInt();
        const QString name = m.captured(3).trimmed();
        const int volPct = qBound(0, qRound(m.captured(4).toDouble() * 100.0), 150);
        const bool muted = !m.captured(5).isEmpty();

        const QVariantMap item{
            {QStringLiteral("id"), id},
            {QStringLiteral("name"), name},
            {QStringLiteral("isDefault"), isDefault},
            {QStringLiteral("volume"), volPct},
            {QStringLiteral("muted"), muted}
        };

        if (sec == Sinks) {
            sinksOut.append(item);
            if (isDefault) {
                defaultVolOut = qBound(0, volPct, 100);
                defaultMutedOut = muted;
            }
        } else if (sec == Sources) {
            sourcesOut.append(item);
        }
    }
}

void SystemTrayBackend::refreshMedia()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface()) {
        return;
    }

    const QDBusReply<QStringList> namesReply = bus.interface()->registeredServiceNames();
    if (!namesReply.isValid()) {
        return;
    }

    QString chosenService;
    QString chosenPlayer;
    QString chosenTitle;
    QString chosenArtist;
    bool chosenPlaying = false;

    for (const QString &service : namesReply.value()) {
        if (!service.startsWith(QStringLiteral("org.mpris.MediaPlayer2."))) {
            continue;
        }
        // Raw Properties.GetAll with a short timeout: QDBusInterface introspects the peer and
        // property() blocks for the 25 s default, so a hung player froze the whole shell.
        const auto getAll = [&bus, &service](const QString &iface) {
            QDBusMessage call = QDBusMessage::createMethodCall(
                service, QStringLiteral("/org/mpris/MediaPlayer2"),
                QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
            call << iface;
            const QDBusReply<QVariantMap> reply = bus.call(call, QDBus::Block, 300);
            return reply.isValid() ? reply.value() : QVariantMap();
        };
        const QVariantMap playerProps = getAll(QStringLiteral("org.mpris.MediaPlayer2.Player"));
        if (playerProps.isEmpty()) {
            continue;
        }

        const QString status = playerProps.value(QStringLiteral("PlaybackStatus")).toString();
        const bool isPlaying = (status == QStringLiteral("Playing"));
        const QVariantMap meta = qdbus_cast<QVariantMap>(playerProps.value(QStringLiteral("Metadata")));
        const QString title = meta.value(QStringLiteral("xesam:title")).toString();
        const QStringList artists = meta.value(QStringLiteral("xesam:artist")).toStringList();
        const QString artist = artists.isEmpty() ? QString() : artists.join(QStringLiteral(", "));
        const QString identity = getAll(QStringLiteral("org.mpris.MediaPlayer2"))
                                     .value(QStringLiteral("Identity")).toString();

        // Prefer actively playing service, otherwise first valid MPRIS player
        if (chosenService.isEmpty() || isPlaying) {
            chosenService = service;
            chosenPlayer = identity.isEmpty() ? service.mid(23) : identity;
            chosenTitle = title;
            chosenArtist = artist;
            chosenPlaying = isPlaying;
            if (isPlaying) {
                break;
            }
        }
    }

    m_mediaService = chosenService;
    m_mediaAvailable = !chosenService.isEmpty();
    m_mediaPlayer = chosenPlayer;
    m_mediaTitle = chosenTitle.isEmpty() ? QStringLiteral("Aucun média") : chosenTitle;
    m_mediaArtist = chosenArtist;
    m_mediaPlaying = chosenPlaying;
    Q_EMIT mediaChanged();
}

static void callMprisMethod(const QString &service, const QString &method)
{
    if (service.isEmpty()) return;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        service,
        QStringLiteral("/org/mpris/MediaPlayer2"),
        QStringLiteral("org.mpris.MediaPlayer2.Player"),
        method);
    QDBusConnection::sessionBus().asyncCall(msg);
}

void SystemTrayBackend::mediaPlayPause()
{
    callMprisMethod(m_mediaService, QStringLiteral("PlayPause"));
    m_mediaPlaying = !m_mediaPlaying;
    Q_EMIT mediaChanged();
}

void SystemTrayBackend::mediaNext()
{
    callMprisMethod(m_mediaService, QStringLiteral("Next"));
}

void SystemTrayBackend::mediaPrevious()
{
    callMprisMethod(m_mediaService, QStringLiteral("Previous"));
}

QVariantList SystemTrayBackend::notifications() const { return m_notifications; }
int SystemTrayBackend::notificationCount() const { return m_notifications.size(); }
bool SystemTrayBackend::doNotDisturb() const { return m_doNotDisturb; }

void SystemTrayBackend::setDoNotDisturb(bool dnd)
{
    if (m_doNotDisturb == dnd) return;
    m_doNotDisturb = dnd;
    saveNotifications();
    Q_EMIT doNotDisturbChanged();
}

void SystemTrayBackend::loadNotifications()
{
    QFile file(m_notifPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        return;
    }
    const QJsonObject root = doc.object();
    const bool dnd = root.value(QStringLiteral("doNotDisturb")).toBool(false);
    const QVariantList loaded = root.value(QStringLiteral("items")).toArray().toVariantList();

    for (const QVariant &v : loaded) {
        const uint id = v.toMap().value(QStringLiteral("id")).toUInt();
        if (id >= m_nextNotifId) {
            m_nextNotifId = id + 1;
        }
    }

    if (m_doNotDisturb != dnd) {
        m_doNotDisturb = dnd;
        Q_EMIT doNotDisturbChanged();
    }
    if (m_notifications != loaded) {
        m_notifications = loaded;
        Q_EMIT notificationsChanged();
    }
}

void SystemTrayBackend::saveNotifications()
{
    const QFileInfo fi(m_notifPath);
    QDir().mkpath(fi.absolutePath());
    QSaveFile file(m_notifPath);
    if (!file.open(QIODevice::WriteOnly)) {
        return;
    }
    QJsonObject root;
    root.insert(QStringLiteral("doNotDisturb"), m_doNotDisturb);
    root.insert(QStringLiteral("items"), QJsonArray::fromVariantList(m_notifications));
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();

    if (QFileInfo::exists(m_notifPath) && !m_notifWatcher.files().contains(m_notifPath)) {
        m_notifWatcher.addPath(m_notifPath);
    }
}

void SystemTrayBackend::startNotificationServer()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        return;
    }
    bus.registerObject(QStringLiteral("/org/freedesktop/Notifications"),
                       this,
                       QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals);
    m_isNotificationServer = bus.registerService(QStringLiteral("org.freedesktop.Notifications"));

    bus.connect(QString(),
                QString(),
                QStringLiteral("com.canonical.Unity.LauncherEntry"),
                QStringLiteral("Update"),
                this,
                SLOT(onUnityLauncherUpdate(QString,QVariantMap)));

    if (!m_sniWatcher) {
        m_sniWatcher = new StatusNotifierWatcherObj(this);
        connect(m_sniWatcher, &StatusNotifierWatcherObj::itemsChanged, this, &SystemTrayBackend::scheduleTrayRefresh);
        bus.registerObject(QStringLiteral("/StatusNotifierWatcher"),
                           m_sniWatcher,
                           QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportAllProperties | QDBusConnection::ExportAllSignals);
        bus.registerService(QStringLiteral("org.kde.StatusNotifierWatcher"));

        // Listen for dynamic icon/title/tooltip/status updates emitted by Electron, Steam, Qt & GTK tray apps.
        const QString sniIface = QStringLiteral("org.kde.StatusNotifierItem");
        for (const char *sig : {"NewIcon", "NewTitle", "NewToolTip", "NewStatus", "NewAttentionIcon"}) {
            bus.connect(QString(), QString(), sniIface, QLatin1String(sig),
                        this, SLOT(scheduleTrayRefresh()));
        }
        refreshTrayItems();
    }

    if (!m_eventMonitor) {
        m_eventMonitor = new SystemEventMonitor(this, this);
        m_eventMonitor->start();
    }
}

void SystemTrayBackend::clearNotifications()
{
    if (m_notifications.isEmpty()) {
        return;
    }
    QList<uint> closedIds;
    closedIds.reserve(m_notifications.size());
    for (const QVariant &v : m_notifications) {
        closedIds.append(v.toMap().value(QStringLiteral("id")).toUInt());
    }
    m_notifications.clear();
    saveNotifications();
    Q_EMIT notificationsChanged();

    if (m_isNotificationServer) {
        for (uint id : closedIds) {
            Q_EMIT NotificationClosed(id, 2); // 2 = dismissed by user
        }
    } else {
        QDBusInterface iface(QStringLiteral("org.freedesktop.Notifications"),
                             QStringLiteral("/org/freedesktop/Notifications"),
                             QStringLiteral("org.freedesktop.Notifications"));
        if (iface.isValid()) {
            for (uint id : closedIds) {
                iface.asyncCall(QStringLiteral("CloseNotification"), id);
            }
        }
    }
}

void SystemTrayBackend::dismissNotification(uint id)
{
    QVariantList updated;
    for (const QVariant &v : m_notifications) {
        if (v.toMap().value(QStringLiteral("id")).toUInt() != id) {
            updated.append(v);
        }
    }
    if (updated.size() != m_notifications.size()) {
        m_notifications = updated;
        saveNotifications();
        Q_EMIT notificationsChanged();
        if (m_isNotificationServer) {
            Q_EMIT NotificationClosed(id, 2);
        } else {
            QDBusInterface iface(QStringLiteral("org.freedesktop.Notifications"),
                                 QStringLiteral("/org/freedesktop/Notifications"),
                                 QStringLiteral("org.freedesktop.Notifications"));
            if (iface.isValid()) {
                iface.asyncCall(QStringLiteral("CloseNotification"), id);
            }
        }
    }
}

void SystemTrayBackend::invokeNotificationAction(uint id, const QString &actionKey)
{
    if (actionKey.isEmpty()) {
        return;
    }
    if (m_isNotificationServer) {
        performInvokeAction(id, actionKey);
    } else {
        QDBusInterface iface(QStringLiteral("org.freedesktop.Notifications"),
                             QStringLiteral("/org/freedesktop/Notifications"),
                             QStringLiteral("org.freedesktop.Notifications"));
        if (iface.isValid()) {
            iface.asyncCall(QStringLiteral("InvokeAction"), id, actionKey);
        }
    }
}

bool SystemTrayBackend::isAetherExecutable(const QString &exePath)
{
    return QFileInfo(exePath).fileName().startsWith(QStringLiteral("aether-"));
}

// A client of the session bus is trusted for the Aether-only methods when it is one of our own binaries.
// A sandboxed application reaches the bus through xdg-dbus-proxy, whose executable is not one of ours.
static bool isTrustedCaller(const QDBusMessage &msg)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.interface()) {
        return false;
    }
    const QDBusReply<uint> pid = bus.interface()->servicePid(msg.service());
    if (!pid.isValid() || pid.value() == 0) {
        return false;
    }
    const QString exe = QFile::symLinkTarget(QStringLiteral("/proc/%1/exe").arg(pid.value()));
    return SystemTrayBackend::isAetherExecutable(exe);
}

static void refuseCaller(const QDBusMessage &msg)
{
    msg.setDelayedReply(true);
    QDBusConnection::sessionBus().send(msg.createErrorReply(
        QDBusError::AccessDenied, QStringLiteral("Reserved to Aether components")));
}

void SystemTrayBackend::InvokeAction(uint id, const QString &actionKey, const QDBusMessage &msg)
{
    if (!isTrustedCaller(msg)) {
        refuseCaller(msg);
        return;
    }
    performInvokeAction(id, actionKey);
}

void SystemTrayBackend::performInvokeAction(uint id, const QString &actionKey)
{
    if (actionKey.isEmpty()) {
        return;
    }
    if (actionKey == QStringLiteral("open-store")) {
        const QString storeBin = QStandardPaths::findExecutable(QStringLiteral("aether-store"));
        if (!storeBin.isEmpty()) {
            QProcess::startDetached(storeBin, {});
        }
    }
    Q_EMIT ActionInvoked(id, actionKey);
    bool resident = false;
    for (const QVariant &v : m_notifications) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("id")).toUInt() == id) {
            resident = m.value(QStringLiteral("resident")).toBool();
            break;
        }
    }
    if (!resident) {
        dismissNotification(id);
    }
}

void SystemTrayBackend::checkSystemUpdates()
{
    if (m_eventMonitor) {
        m_eventMonitor->checkUpdatesNow();
        return;
    }
    QDBusInterface iface(QStringLiteral("org.freedesktop.Notifications"),
                         QStringLiteral("/org/freedesktop/Notifications"),
                         QStringLiteral("org.freedesktop.Notifications"));
    if (iface.isValid()) {
        iface.asyncCall(QStringLiteral("CheckSystemUpdates"));
    }
}

void SystemTrayBackend::CheckSystemUpdates(const QDBusMessage &msg)
{
    if (!isTrustedCaller(msg)) {
        refuseCaller(msg);
        return;
    }
    if (m_eventMonitor) {
        m_eventMonitor->checkUpdatesNow();
    }
}

QStringList SystemTrayBackend::GetCapabilities()
{
    return {
        QStringLiteral("actions"),
        QStringLiteral("body"),
        QStringLiteral("body-markup"),
        QStringLiteral("icon-static"),
        QStringLiteral("persistence")
    };
}

QStringList SystemTrayBackend::serverInformation()
{
    return {
        QStringLiteral("Aether Desktop"),
        QStringLiteral("Aether"),
        QStringLiteral("0.1.0"),
        QStringLiteral("1.2")
    };
}

void SystemTrayBackend::GetServerInformation(const QDBusMessage &msg)
{
    msg.setDelayedReply(true);
    const QStringList info = serverInformation();
    QVariantList replyArgs;
    replyArgs.reserve(info.size());
    for (const QString &s : info) {
        replyArgs.append(s);
    }
    QDBusConnection::sessionBus().send(msg.createReply(replyArgs));
}

static QString stripNotificationMarkup(QString text)
{
    text.replace(QRegularExpression(QStringLiteral("<br\\s*/?>"), QRegularExpression::CaseInsensitiveOption),
                 QStringLiteral("\n"));
    text.remove(QRegularExpression(QStringLiteral("<[^>]+>")));
    text.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    text.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
    text.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
    text.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
    return text.trimmed();
}

uint SystemTrayBackend::Notify(const QString &appName,
                               uint replacesId,
                               const QString &appIcon,
                               const QString &summary,
                               const QString &body,
                               const QStringList &actions,
                               const QVariantMap &hints,
                               int expireTimeout)
{
    Q_UNUSED(expireTimeout)

    const uint id = (replacesId > 0) ? replacesId : m_nextNotifId++;
    const QDateTime now = QDateTime::currentDateTime();
    const QString timeStr = now.toString(QStringLiteral("HH:mm"));
    const QString desktopEntry = hints.value(QStringLiteral("desktop-entry")).toString();
    const int urgency = std::clamp(hints.value(QStringLiteral("urgency"), 1).toInt(), 0, 2);
    const QString category = hints.value(QStringLiteral("category")).toString();
    const bool resident = hints.value(QStringLiteral("resident"), false).toBool();

    // Resolve application name and icon cleanly even when clients only send desktop-entry or image-path.
    static AppIdentityIndex identityIndex;
    AppIdentity identity;
    if (!desktopEntry.isEmpty()) {
        identity = identityIndex.lookup(desktopEntry);
    }
    if (identity.desktopId.isEmpty() && !appName.isEmpty()) {
        identity = identityIndex.lookup(appName);
    }

    QString resolvedName = appName.trimmed();
    if (resolvedName.isEmpty()) {
        resolvedName = identity.name.isEmpty() ? QStringLiteral("Système") : identity.name;
    }

    QString resolvedIcon = appIcon.trimmed();
    if (resolvedIcon.isEmpty()) {
        resolvedIcon = hints.value(QStringLiteral("image-path")).toString().trimmed();
    }
    if (resolvedIcon.isEmpty()) {
        resolvedIcon = hints.value(QStringLiteral("image_path")).toString().trimmed();
    }
    if (resolvedIcon.isEmpty() && !identity.iconName.isEmpty()) {
        resolvedIcon = identity.iconName;
    }
    if (resolvedIcon.startsWith(QStringLiteral("file://"))) {
        resolvedIcon = resolvedIcon.mid(7);
    }

    QVariantList actionList;
    bool hasDefaultAction = false;
    for (int i = 0; i + 1 < actions.size(); i += 2) {
        const QString key = actions.at(i);
        const QString label = actions.at(i + 1).trimmed();
        if (key == QStringLiteral("default")) {
            hasDefaultAction = true;
        }
        if (!label.isEmpty()) {
            actionList.append(QVariantMap{
                {QStringLiteral("key"), key},
                {QStringLiteral("label"), label}
            });
        }
    }

    const QVariantMap item{
        {QStringLiteral("id"), id},
        {QStringLiteral("appName"), resolvedName},
        {QStringLiteral("appIcon"), resolvedIcon},
        {QStringLiteral("desktopEntry"), desktopEntry.isEmpty() ? identity.desktopId : desktopEntry},
        {QStringLiteral("summary"), stripNotificationMarkup(summary)},
        {QStringLiteral("body"), stripNotificationMarkup(body)},
        {QStringLiteral("time"), timeStr},
        {QStringLiteral("timestamp"), now.toMSecsSinceEpoch()},
        {QStringLiteral("urgency"), urgency},
        {QStringLiteral("category"), category},
        {QStringLiteral("resident"), resident},
        {QStringLiteral("hasDefaultAction"), hasDefaultAction},
        {QStringLiteral("actions"), actionList}
    };

    // Replace existing if replacesId matched, else prepend newest
    QVariantList updated;
    updated.append(item);
    for (const QVariant &v : m_notifications) {
        if (replacesId == 0 || v.toMap().value(QStringLiteral("id")).toUInt() != replacesId) {
            updated.append(v);
        }
    }
    while (updated.size() > 100) {
        updated.removeLast();
    }

    m_notifications = updated;
    saveNotifications();
    Q_EMIT notificationsChanged();
    return id;
}

void SystemTrayBackend::CloseNotification(uint id)
{
    QVariantList updated;
    for (const QVariant &v : m_notifications) {
        if (v.toMap().value(QStringLiteral("id")).toUInt() != id) {
            updated.append(v);
        }
    }
    if (updated.size() != m_notifications.size()) {
        m_notifications = updated;
        saveNotifications();
        Q_EMIT notificationsChanged();
        if (m_isNotificationServer) {
            Q_EMIT NotificationClosed(id, 3); // 3 = closed by CloseNotification call
        }
    }
}

int SystemTrayBackend::badgeRevision() const { return m_badgeRevision; }

void SystemTrayBackend::onUnityLauncherUpdate(const QString &appUri, const QVariantMap &properties)
{
    const bool visible = properties.value(QStringLiteral("count-visible"), true).toBool();
    const int count = visible ? properties.value(QStringLiteral("count"), 0).toInt() : 0;
    const QString key = appUri.toLower();
    if (count > 0) {
        m_unityBadges.insert(key, count);
    } else {
        m_unityBadges.remove(key);
    }
    ++m_badgeRevision;
    Q_EMIT badgesChanged();
}

static bool appTokensMatch(const QString &needle, const QString &candidate)
{
    if (needle.isEmpty() || candidate.isEmpty()) return false;
    const QString n = needle.toLower();
    const QString c = candidate.toLower();
    return c == n || c.contains(n) || n.contains(c);
}

int SystemTrayBackend::badgeCountForApp(const QString &appId, const QString &label, const QStringList &cmds) const
{
    QString baseId = appId.toLower();
    if (baseId.endsWith(QStringLiteral(".desktop"))) {
        baseId.chop(8);
    }
    QStringList tokens;
    if (!baseId.isEmpty()) tokens << baseId;
    if (!label.isEmpty()) tokens << label.toLower();
    for (const QString &cmd : cmds) {
        const QString c = cmd.section(QLatin1Char('/'), -1).toLower();
        if (!c.isEmpty() && c != QStringLiteral("flatpak")) {
            tokens << c;
        }
    }

    // 1. Check Unity LauncherEntry counts (Discord, Vesktop, Telegram, Thunderbird, etc.)
    for (auto it = m_unityBadges.constBegin(); it != m_unityBadges.constEnd(); ++it) {
        for (const QString &t : tokens) {
            if (appTokensMatch(t, it.key())) {
                return it.value().toInt();
            }
        }
    }

    // 2. Fallback: count matching unread notifications in m_notifications
    int count = 0;
    for (const QVariant &v : m_notifications) {
        const QVariantMap m = v.toMap();
        const QString appName = m.value(QStringLiteral("appName")).toString();
        const QString desktopEntry = m.value(QStringLiteral("desktopEntry")).toString();
        const QString appIcon = m.value(QStringLiteral("appIcon")).toString();
        bool matched = false;
        for (const QString &t : tokens) {
            if (appTokensMatch(t, desktopEntry) || appTokensMatch(t, appName) || appTokensMatch(t, appIcon)) {
                matched = true;
                break;
            }
        }
        if (matched) ++count;
    }
    return count;
}

bool SystemTrayBackend::bluetoothAvailable() const { return m_bluetoothAvailable; }
bool SystemTrayBackend::bluetoothEnabled() const { return m_bluetoothEnabled; }
bool SystemTrayBackend::bluetoothScanning() const { return m_bluetoothScanning; }
QVariantList SystemTrayBackend::bluetoothDevices() const { return m_bluetoothDevices; }

void SystemTrayBackend::refreshBluetooth()
{
    if (QStandardPaths::findExecutable(QStringLiteral("bluetoothctl")).isEmpty()) {
        m_bluetoothAvailable = false;
        Q_EMIT bluetoothChanged();
        return;
    }

    QProcess showProc;
    showProc.start(QStringLiteral("bluetoothctl"), {QStringLiteral("show")});
    if (!showProc.waitForFinished(1500)) {
        return;
    }
    const QString showOut = QString::fromUtf8(showProc.readAllStandardOutput());
    m_bluetoothAvailable = showOut.contains(QStringLiteral("Controller "));
    m_bluetoothEnabled = showOut.contains(QStringLiteral("Powered: yes"));

    QSet<QString> connectedMacs;
    QProcess connProc;
    connProc.start(QStringLiteral("bluetoothctl"), {QStringLiteral("devices"), QStringLiteral("Connected")});
    if (connProc.waitForFinished(1500)) {
        const QStringList connLines = QString::fromUtf8(connProc.readAllStandardOutput()).split(QLatin1Char('\n'));
        for (const QString &line : connLines) {
            if (line.startsWith(QStringLiteral("Device "))) {
                const QString mac = line.section(QLatin1Char(' '), 1, 1).trimmed();
                if (!mac.isEmpty()) connectedMacs.insert(mac);
            }
        }
    }

    QVariantList devices;
    QProcess devProc;
    devProc.start(QStringLiteral("bluetoothctl"), {QStringLiteral("devices")});
    if (devProc.waitForFinished(1500)) {
        const QStringList devLines = QString::fromUtf8(devProc.readAllStandardOutput()).split(QLatin1Char('\n'));
        for (const QString &line : devLines) {
            if (!line.startsWith(QStringLiteral("Device "))) continue;
            const QString mac = line.section(QLatin1Char(' '), 1, 1).trimmed();
            const QString name = line.section(QLatin1Char(' '), 2).trimmed();
            if (mac.isEmpty()) continue;
            devices.append(QVariantMap{
                {QStringLiteral("mac"), mac},
                {QStringLiteral("name"), name.isEmpty() ? mac : name},
                {QStringLiteral("connected"), connectedMacs.contains(mac)}
            });
        }
    }

    m_bluetoothDevices = devices;
    Q_EMIT bluetoothChanged();
}

void SystemTrayBackend::setBluetoothEnabled(bool enabled)
{
    QProcess::execute(QStringLiteral("bluetoothctl"),
                      {QStringLiteral("power"), enabled ? QStringLiteral("on") : QStringLiteral("off")});
    refreshBluetooth();
}

void SystemTrayBackend::scanBluetooth()
{
    if (m_bluetoothScanning || QStandardPaths::findExecutable(QStringLiteral("bluetoothctl")).isEmpty()) {
        return;
    }
    m_bluetoothScanning = true;
    Q_EMIT bluetoothChanged();

    auto *proc = new QProcess(this);
    connect(proc, &QProcess::finished, this, [this, proc]() {
        m_bluetoothScanning = false;
        refreshBluetooth();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("bluetoothctl"), {QStringLiteral("--timeout"), QStringLiteral("5"), QStringLiteral("scan"), QStringLiteral("on")});
}

void SystemTrayBackend::toggleBluetoothDevice(const QString &mac, bool currentlyConnected)
{
    if (mac.isEmpty()) return;
    auto *proc = new QProcess(this);
    connect(proc, &QProcess::finished, this, [this, proc]() {
        refreshBluetooth();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("bluetoothctl"),
                {currentlyConnected ? QStringLiteral("disconnect") : QStringLiteral("connect"), mac});
}

StatusNotifierWatcherObj::StatusNotifierWatcherObj(QObject *parent)
    : QObject(parent)
    , m_watcher(this)
{
    m_watcher.setConnection(QDBusConnection::sessionBus());
    m_watcher.setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(&m_watcher, &QDBusServiceWatcher::serviceUnregistered, this, &StatusNotifierWatcherObj::removeService);
}

QStringList StatusNotifierWatcherObj::registeredItems() const { return m_items; }

void StatusNotifierWatcherObj::addOrRefreshItem(const QString &key)
{
    if (!m_items.contains(key)) {
        m_items.append(key);
        const QString svc = key.section(QLatin1Char('|'), 0, 0);
        if (!svc.isEmpty()) {
            m_watcher.addWatchedService(svc);
        }
        Q_EMIT StatusNotifierItemRegistered(key);
    }
    Q_EMIT itemsChanged();
}

void StatusNotifierWatcherObj::removeService(const QString &service)
{
    bool changed = false;
    for (int i = m_items.size() - 1; i >= 0; --i) {
        if (m_items.at(i).section(QLatin1Char('|'), 0, 0) == service) {
            const QString removed = m_items.takeAt(i);
            Q_EMIT StatusNotifierItemUnregistered(removed);
            changed = true;
        }
    }
    m_watcher.removeWatchedService(service);
    if (changed) {
        Q_EMIT itemsChanged();
    }
}

void StatusNotifierWatcherObj::RegisterStatusNotifierItem(const QString &serviceOrPath, const QDBusMessage &msg)
{
    QString service;
    QString path;
    if (serviceOrPath.startsWith(QLatin1Char('/'))) {
        service = msg.service();
        path = serviceOrPath;
    } else {
        service = serviceOrPath;
        path = QStringLiteral("/StatusNotifierItem");
    }
    if (service.isEmpty()) {
        return;
    }
    addOrRefreshItem(service + QLatin1Char('|') + path);
}

void StatusNotifierWatcherObj::RegisterStatusNotifierHost(const QString &service)
{
    Q_UNUSED(service)
}

QVariantList SystemTrayBackend::trayItems() const { return m_trayItems; }

void SystemTrayBackend::scheduleTrayRefresh()
{
    if (m_trayRefreshScheduled) {
        return;
    }
    m_trayRefreshScheduled = true;
    QTimer::singleShot(120, this, [this]() {
        m_trayRefreshScheduled = false;
        refreshTrayItems();
    });
}

static QString pixmapPropToDataUrl(const QVariant &prop)
{
    const QImage image = decodeTrayIconPixmap(prop.value<QDBusArgument>());
    if (image.isNull()) return {};

    QByteArray pngBytes;
    QBuffer buf(&pngBytes);
    if (!buf.open(QIODevice::WriteOnly) || !image.save(&buf, "PNG")) return {};
    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(pngBytes.toBase64());
}

static QString processNameForBusService(const QDBusConnection &bus, const QString &service)
{
    if (!bus.interface()) {
        return {};
    }
    const QDBusReply<uint> pidReply = bus.interface()->servicePid(service);
    if (!pidReply.isValid() || pidReply.value() == 0) {
        return {};
    }
    QFile commFile(QStringLiteral("/proc/%1/comm").arg(pidReply.value()));
    if (commFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString::fromUtf8(commFile.readAll()).trimmed();
    }
    return {};
}

static bool isGenericTrayId(const QString &value)
{
    const QString lower = value.trimmed().toLower();
    return lower.isEmpty()
        || lower.startsWith(QStringLiteral("chrome_status_icon"))
        || lower.startsWith(QStringLiteral("sni-"))
        || lower.startsWith(QStringLiteral("appindicator"))
        || lower.startsWith(QStringLiteral("statusnotifieritem"));
}

static QString findIconInThemePath(const QString &themePath, const QString &iconName)
{
    if (themePath.isEmpty() || iconName.isEmpty()) {
        return {};
    }
    const QDir dir(themePath);
    if (!dir.exists()) {
        return {};
    }
    for (const QString &ext : {QStringLiteral(".svg"), QStringLiteral(".png"), QStringLiteral(".xpm"), QString()}) {
        const QString direct = dir.filePath(iconName + ext);
        if (QFileInfo::exists(direct)) {
            return direct;
        }
    }
    for (const QString &sub : {QStringLiteral("hicolor/scalable/apps"),
                               QStringLiteral("hicolor/48x48/apps"),
                               QStringLiteral("hicolor/32x32/apps"),
                               QStringLiteral("hicolor/24x24/apps"),
                               QStringLiteral("hicolor/22x22/apps")}) {
        for (const QString &ext : {QStringLiteral(".svg"), QStringLiteral(".png")}) {
            const QString cand = dir.filePath(sub + QLatin1Char('/') + iconName + ext);
            if (QFileInfo::exists(cand)) {
                return cand;
            }
        }
    }
    return {};
}

void SystemTrayBackend::refreshTrayItems()
{
    QVariantList result;
    if (!m_sniWatcher) {
        return;
    }

    static AppIdentityIndex identityIndex;
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QStringList items = m_sniWatcher->registeredItems();

    // All requests are in flight together: the wait is that of the slowest item (300 ms at most),
    // not the sum of every item.
    struct PendingItem {
        QString service;
        QString path;
        QDBusPendingCall call;
    };
    QList<PendingItem> pending;
    for (const QString &entry : items) {
        const QString service = entry.section(QLatin1Char('|'), 0, 0);
        const QString path = entry.section(QLatin1Char('|'), 1);
        if (service.isEmpty() || path.isEmpty()) continue;

        QDBusMessage call = QDBusMessage::createMethodCall(
            service, path,
            QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("GetAll"));
        call << QStringLiteral("org.kde.StatusNotifierItem");
        pending.append({service, path, bus.asyncCall(call, 300)});
    }

    for (PendingItem &item : pending) {
        const QString service = item.service;
        const QString path = item.path;
        item.call.waitForFinished();
        const QDBusPendingReply<QVariantMap> reply = item.call;
        if (reply.isError()) continue;

        const QVariantMap props = reply.argumentAt<0>();
        const QString status = props.value(QStringLiteral("Status")).toString();
        if (status == QStringLiteral("Passive")) continue;

        const QString id = props.value(QStringLiteral("Id")).toString().trimmed();
        const QString rawTitle = props.value(QStringLiteral("Title")).toString().trimmed();
        const QString tooltipTitle = extractTrayToolTipTitle(props.value(QStringLiteral("ToolTip")));
        const QString iconName = props.value(QStringLiteral("IconName")).toString().trimmed();
        const QString iconThemePath = props.value(QStringLiteral("IconThemePath")).toString().trimmed();
        const bool itemIsMenu = props.value(QStringLiteral("ItemIsMenu")).toBool();
        const QString procName = processNameForBusService(bus, service);

        // Resolve .desktop identity (exact name & icon as shown in the Start Menu)
        AppIdentity identity;
        for (const QString &candidate : {id, tooltipTitle, rawTitle, procName}) {
            if (!isGenericTrayId(candidate)) {
                identity = identityIndex.lookup(candidate);
                if (!identity.desktopId.isEmpty()) {
                    break;
                }
            }
        }

        // Clean human-readable application name (never expose "chrome_status_icon_1")
        QString displayName;
        if (!identity.name.isEmpty()) {
            displayName = identity.name;
        } else if (!tooltipTitle.isEmpty() && !isGenericTrayId(tooltipTitle)) {
            displayName = tooltipTitle;
        } else if (!rawTitle.isEmpty() && !isGenericTrayId(rawTitle)) {
            displayName = rawTitle;
        } else if (!procName.isEmpty()) {
            displayName = procName;
            displayName[0] = displayName.at(0).toUpper();
        } else {
            displayName = id.isEmpty() ? tr("Application") : id;
        }

        // Resolve the best matching icon: .desktop theme icon, explicit theme/file icon, or app pixmap
        QString iconSource;
        if (!iconName.isEmpty()) {
            if (iconName.startsWith(QLatin1Char('/')) && QFileInfo::exists(iconName)) {
                iconSource = QStringLiteral("file://") + iconName;
            } else {
                const QString fromThemePath = findIconInThemePath(iconThemePath, iconName);
                if (!fromThemePath.isEmpty()) {
                    iconSource = QStringLiteral("file://") + fromThemePath;
                } else if (!QIcon::fromTheme(iconName).isNull()) {
                    iconSource = QStringLiteral("image://theme/") + iconName;
                }
            }
        }
        // Prefer the real application icon from its .desktop entry over monochrome/empty tray pixmaps
        // when no explicit IconName matched (e.g. Electron apps like ChatGPT with chrome_status_icon_1).
        if (iconSource.isEmpty() && !identity.iconName.isEmpty()) {
            if (identity.iconName.startsWith(QLatin1Char('/')) && QFileInfo::exists(identity.iconName)) {
                iconSource = QStringLiteral("file://") + identity.iconName;
            } else if (!QIcon::fromTheme(identity.iconName).isNull()) {
                iconSource = QStringLiteral("image://theme/") + identity.iconName;
            }
        }
        if (iconSource.isEmpty()) {
            const QString pixmapUrl = pixmapPropToDataUrl(props.value(QStringLiteral("IconPixmap")));
            if (!pixmapUrl.isEmpty()) {
                iconSource = pixmapUrl;
            }
        }

        result.append(QVariantMap{
            {QStringLiteral("service"), service},
            {QStringLiteral("path"), path},
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), displayName},
            {QStringLiteral("iconSource"), iconSource.isEmpty() ? QStringLiteral("image://theme/application-x-executable") : iconSource},
            {QStringLiteral("itemIsMenu"), itemIsMenu}
        });
    }

    m_trayItems = result;
    Q_EMIT trayItemsChanged();
}

void SystemTrayBackend::activateTrayItem(const QString &service, const QString &path, int x, int y)
{
    if (service.isEmpty() || path.isEmpty()) return;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        service, path,
        QStringLiteral("org.kde.StatusNotifierItem"),
        QStringLiteral("Activate"));
    msg << x << y;
    QDBusConnection::sessionBus().asyncCall(msg);
}

void SystemTrayBackend::contextMenuTrayItem(const QString &service, const QString &path, int x, int y)
{
    if (service.isEmpty() || path.isEmpty()) return;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        service, path,
        QStringLiteral("org.kde.StatusNotifierItem"),
        QStringLiteral("ContextMenu"));
    msg << x << y;
    QDBusConnection::sessionBus().asyncCall(msg);
}
