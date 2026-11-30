#include "SystemTrayBackend.h"

#include <QBuffer>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QVariantMap>

SystemTrayBackend::SystemTrayBackend(QObject *parent)
    : QObject(parent)
{
    const QString cfgRoot = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    m_notifPath = QDir(cfgRoot).filePath(QStringLiteral("aether/notifications.json"));
    loadNotifications();

    if (QFileInfo::exists(m_notifPath)) {
        m_notifWatcher.addPath(m_notifPath);
    } else {
        m_notifWatcher.addPath(QFileInfo(m_notifPath).absolutePath());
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

        m_wifiNetworks.clear();
        const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            const QStringList cols = line.split(QLatin1Char(':'));
            if (cols.size() < 4) continue;
            const QString active = cols.at(0);
            const QString ssid = cols.at(1).trimmed();
            if (ssid.isEmpty()) continue;
            m_wifiNetworks.append(QVariantMap{
                {QStringLiteral("active"), active == QStringLiteral("yes")},
                {QStringLiteral("ssid"), ssid},
                {QStringLiteral("signal"), cols.at(2).toInt()},
                {QStringLiteral("security"), cols.at(3).isEmpty() ? tr("Ouvert") : cols.at(3)}
            });
            if (m_wifiNetworks.size() >= 12) break;
        }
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
        QDBusInterface rootIface(service,
                                  QStringLiteral("/org/mpris/MediaPlayer2"),
                                  QStringLiteral("org.mpris.MediaPlayer2"),
                                  bus);
        QDBusInterface playerIface(service,
                                    QStringLiteral("/org/mpris/MediaPlayer2"),
                                    QStringLiteral("org.mpris.MediaPlayer2.Player"),
                                    bus);
        if (!playerIface.isValid()) {
            continue;
        }

        const QString status = playerIface.property("PlaybackStatus").toString();
        const bool isPlaying = (status == QStringLiteral("Playing"));
        const QVariantMap meta = qdbus_cast<QVariantMap>(playerIface.property("Metadata"));
        const QString title = meta.value(QStringLiteral("xesam:title")).toString();
        const QStringList artists = meta.value(QStringLiteral("xesam:artist")).toStringList();
        const QString artist = artists.isEmpty() ? QString() : artists.join(QStringLiteral(", "));
        const QString identity = rootIface.property("Identity").toString();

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
    QFile file(m_notifPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }
    QJsonObject root;
    root.insert(QStringLiteral("doNotDisturb"), m_doNotDisturb);
    root.insert(QStringLiteral("items"), QJsonArray::fromVariantList(m_notifications));
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.close();

    if (!m_notifWatcher.files().contains(m_notifPath)) {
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
                       QDBusConnection::ExportAllSlots);
    bus.registerService(QStringLiteral("org.freedesktop.Notifications"));

    bus.connect(QString(),
                QString(),
                QStringLiteral("com.canonical.Unity.LauncherEntry"),
                QStringLiteral("Update"),
                this,
                SLOT(onUnityLauncherUpdate(QString,QVariantMap)));

    if (!m_sniWatcher) {
        m_sniWatcher = new StatusNotifierWatcherObj(this);
        connect(m_sniWatcher, &StatusNotifierWatcherObj::itemsChanged, this, &SystemTrayBackend::refreshTrayItems);
        bus.registerObject(QStringLiteral("/StatusNotifierWatcher"),
                           m_sniWatcher,
                           QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportAllProperties | QDBusConnection::ExportAllSignals);
        bus.registerService(QStringLiteral("org.kde.StatusNotifierWatcher"));
        refreshTrayItems();
    }
}

void SystemTrayBackend::clearNotifications()
{
    if (m_notifications.isEmpty()) {
        return;
    }
    m_notifications.clear();
    saveNotifications();
    Q_EMIT notificationsChanged();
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
    }
}

QStringList SystemTrayBackend::GetCapabilities()
{
    return {QStringLiteral("body"), QStringLiteral("persistence"), QStringLiteral("icon-static")};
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
    Q_UNUSED(actions)
    Q_UNUSED(hints)
    Q_UNUSED(expireTimeout)

    const uint id = (replacesId > 0) ? replacesId : m_nextNotifId++;
    const QString timeStr = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm"));
    const QString desktopEntry = hints.value(QStringLiteral("desktop-entry")).toString();

    const QVariantMap item{
        {QStringLiteral("id"), id},
        {QStringLiteral("appName"), appName.isEmpty() ? QStringLiteral("Système") : appName},
        {QStringLiteral("appIcon"), appIcon},
        {QStringLiteral("desktopEntry"), desktopEntry},
        {QStringLiteral("summary"), summary},
        {QStringLiteral("body"), body},
        {QStringLiteral("time"), timeStr}
    };

    // Replace existing if replacesId matched, else prepend newest
    QVariantList updated;
    updated.append(item);
    for (const QVariant &v : m_notifications) {
        if (replacesId == 0 || v.toMap().value(QStringLiteral("id")).toUInt() != replacesId) {
            updated.append(v);
        }
    }
    while (updated.size() > 30) {
        updated.removeLast();
    }

    m_notifications = updated;
    saveNotifications();
    Q_EMIT notificationsChanged();
    return id;
}

void SystemTrayBackend::CloseNotification(uint id)
{
    dismissNotification(id);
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

static QString pixmapPropToDataUrl(const QVariant &prop)
{
    if (!prop.isValid()) return {};
    const QDBusArgument arg = prop.value<QDBusArgument>();
    if (arg.currentType() != QDBusArgument::ArrayType) return {};

    int bestW = 0;
    int bestH = 0;
    QByteArray bestBytes;

    arg.beginArray();
    while (!arg.atEnd()) {
        int w = 0, h = 0;
        QByteArray raw;
        arg.beginStructure();
        arg >> w >> h >> raw;
        arg.endStructure();
        if (w > bestW && h > 0 && raw.size() >= w * h * 4) {
            bestW = w;
            bestH = h;
            bestBytes = raw;
        }
    }
    arg.endArray();

    if (bestW <= 0 || bestH <= 0 || bestBytes.isEmpty()) return {};

    // SNI IconPixmap is network-byte-order ARGB32 (big-endian: A, R, G, B) -> QImage::Format_RGBA8888 (R, G, B, A)
    QByteArray rgba(bestW * bestH * 4, Qt::Uninitialized);
    const uchar *src = reinterpret_cast<const uchar *>(bestBytes.constData());
    uchar *dst = reinterpret_cast<uchar *>(rgba.data());
    for (int i = 0; i < bestW * bestH; ++i) {
        dst[i * 4 + 0] = src[i * 4 + 1];
        dst[i * 4 + 1] = src[i * 4 + 2];
        dst[i * 4 + 2] = src[i * 4 + 3];
        dst[i * 4 + 3] = src[i * 4 + 0];
    }

    QImage img(reinterpret_cast<const uchar *>(rgba.constData()), bestW, bestH, QImage::Format_RGBA8888);
    QByteArray pngBytes;
    QBuffer buf(&pngBytes);
    buf.open(QIODevice::WriteOnly);
    img.save(&buf, "PNG");
    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(pngBytes.toBase64());
}

void SystemTrayBackend::refreshTrayItems()
{
    QVariantList result;
    if (!m_sniWatcher) {
        return;
    }

    QDBusConnection bus = QDBusConnection::sessionBus();
    const QStringList items = m_sniWatcher->registeredItems();
    for (const QString &entry : items) {
        const QString service = entry.section(QLatin1Char('|'), 0, 0);
        const QString path = entry.section(QLatin1Char('|'), 1);
        if (service.isEmpty() || path.isEmpty()) continue;

        QDBusMessage call = QDBusMessage::createMethodCall(
            service, path,
            QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("GetAll"));
        call << QStringLiteral("org.kde.StatusNotifierItem");
        const QDBusReply<QVariantMap> reply = bus.call(call, QDBus::Block, 300);
        if (!reply.isValid()) continue;

        const QVariantMap props = reply.value();
        const QString status = props.value(QStringLiteral("Status")).toString();
        if (status == QStringLiteral("Passive")) continue;

        const QString id = props.value(QStringLiteral("Id")).toString();
        const QString title = props.value(QStringLiteral("Title")).toString();
        const QString iconName = props.value(QStringLiteral("IconName")).toString();
        const QString iconThemePath = props.value(QStringLiteral("IconThemePath")).toString();
        const bool itemIsMenu = props.value(QStringLiteral("ItemIsMenu")).toBool();

        QString iconSource;
        if (!iconName.isEmpty()) {
            if (iconName.startsWith(QLatin1Char('/')) && QFileInfo::exists(iconName)) {
                iconSource = QStringLiteral("file://") + iconName;
            } else if (!iconThemePath.isEmpty()) {
                const QString cand = QDir(iconThemePath).filePath(iconName + QStringLiteral(".png"));
                if (QFileInfo::exists(cand)) {
                    iconSource = QStringLiteral("file://") + cand;
                }
            }
            if (iconSource.isEmpty()) {
                iconSource = QStringLiteral("image://theme/") + iconName;
            }
        }
        const QString pixmapUrl = pixmapPropToDataUrl(props.value(QStringLiteral("IconPixmap")));
        if (!pixmapUrl.isEmpty() && (iconName.isEmpty() || iconSource.startsWith(QStringLiteral("image://theme/")))) {
            // Prefer exact app-provided pixmap when available (Electron/Steam/ChatGPT)
            iconSource = pixmapUrl;
        }

        result.append(QVariantMap{
            {QStringLiteral("service"), service},
            {QStringLiteral("path"), path},
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title.isEmpty() ? id : title},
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
