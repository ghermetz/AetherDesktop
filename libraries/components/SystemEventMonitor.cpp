#include "SystemEventMonitor.h"
#include "SystemTrayBackend.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QProcess>
#include <QStandardPaths>

namespace {

// NetworkManager NMState values
constexpr uint NM_STATE_DISCONNECTED = 20;
constexpr uint NM_STATE_CONNECTED_LOCAL = 50;
constexpr uint NM_STATE_CONNECTED_SITE = 60;
constexpr uint NM_STATE_CONNECTED_GLOBAL = 70;

// UPower DeviceState values
constexpr uint UPOWER_STATE_CHARGING = 1;
constexpr uint UPOWER_STATE_DISCHARGING = 2;
constexpr uint UPOWER_STATE_FULLY_CHARGED = 4;

QVariantMap unwrapDBusVariantMap(const QVariant &v)
{
    if (v.canConvert<QVariantMap>()) {
        return v.toMap();
    }
    if (v.canConvert<QDBusArgument>()) {
        QVariantMap map;
        const QDBusArgument arg = v.value<QDBusArgument>();
        if (arg.currentType() == QDBusArgument::MapType) {
            arg.beginMap();
            while (!arg.atEnd()) {
                QString key;
                QVariant val;
                arg.beginMapEntry();
                arg >> key >> val;
                arg.endMapEntry();
                map.insert(key, val);
            }
            arg.endMap();
        }
        return map;
    }
    return {};
}

} // namespace

SystemEventMonitor::SystemEventMonitor(SystemTrayBackend *backend, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
{
    m_updateTimer.setInterval(6 * 60 * 60 * 1000); // every 6 hours
    m_updateTimer.setSingleShot(false);
    connect(&m_updateTimer, &QTimer::timeout, this, &SystemEventMonitor::checkUpdatesNow);
}

void SystemEventMonitor::start()
{
    if (m_started || !m_backend) {
        return;
    }
    m_started = true;

    QDBusConnection sysBus = QDBusConnection::systemBus();
    if (sysBus.isConnected()) {
        // 1. UDisks2: USB / removable drives plugged or removed
        sysBus.connect(QStringLiteral("org.freedesktop.UDisks2"),
                       QStringLiteral("/org/freedesktop/UDisks2"),
                       QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                       QStringLiteral("InterfacesAdded"),
                       this,
                       SLOT(onUDisksInterfacesAdded(QDBusObjectPath,QVariantMap)));
        sysBus.connect(QStringLiteral("org.freedesktop.UDisks2"),
                       QStringLiteral("/org/freedesktop/UDisks2"),
                       QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                       QStringLiteral("InterfacesRemoved"),
                       this,
                       SLOT(onUDisksInterfacesRemoved(QDBusObjectPath,QStringList)));

        // 2. BlueZ: Bluetooth device connected / disconnected
        sysBus.connect(QStringLiteral("org.bluez"),
                       QString(),
                       QStringLiteral("org.freedesktop.DBus.Properties"),
                       QStringLiteral("PropertiesChanged"),
                       this,
                       SLOT(onBluezPropertiesChanged(QString,QVariantMap,QStringList,QDBusMessage)));

        // 3. NetworkManager: online / offline transitions (seed initial state silently)
        {
            QDBusInterface nm(QStringLiteral("org.freedesktop.NetworkManager"),
                              QStringLiteral("/org/freedesktop/NetworkManager"),
                              QStringLiteral("org.freedesktop.NetworkManager"),
                              sysBus);
            if (nm.isValid()) {
                m_lastNetworkState = nm.property("State").toUInt();
            }
        }
        sysBus.connect(QStringLiteral("org.freedesktop.NetworkManager"),
                       QStringLiteral("/org/freedesktop/NetworkManager"),
                       QStringLiteral("org.freedesktop.NetworkManager"),
                       QStringLiteral("StateChanged"),
                       this,
                       SLOT(onNetworkStateChanged(uint)));

        // 4. UPower: battery thresholds (only when a battery is present)
        {
            QDBusInterface up(QStringLiteral("org.freedesktop.UPower"),
                              QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice"),
                              QStringLiteral("org.freedesktop.UPower.Device"),
                              sysBus);
            if (up.isValid()) {
                const uint type = up.property("Type").toUInt();
                const bool present = up.property("IsPresent").toBool();
                m_hasBattery = present && (type == 2); // 2 = Battery
                m_lastPowerState = up.property("State").toUInt();
            }
        }
        if (m_hasBattery) {
            sysBus.connect(QStringLiteral("org.freedesktop.UPower"),
                           QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice"),
                           QStringLiteral("org.freedesktop.DBus.Properties"),
                           QStringLiteral("PropertiesChanged"),
                           this,
                           SLOT(onUPowerPropertiesChanged(QString,QVariantMap,QStringList)));
        }
    }

    // 5. Async system updates check (45 s after session start so boot stays instant, then every 6 h)
    QTimer::singleShot(45 * 1000, this, &SystemEventMonitor::checkUpdatesNow);
    m_updateTimer.start();
}

void SystemEventMonitor::emitSystemNotification(const QString &coalesceKey,
                                                const QString &appName,
                                                const QString &iconName,
                                                const QString &summary,
                                                const QString &body,
                                                int urgency,
                                                const QString &desktopEntry,
                                                const QStringList &actions)
{
    if (!m_backend) {
        return;
    }
    // Respect Do Not Disturb for non-critical system events
    if (m_backend->doNotDisturb() && urgency < 2) {
        return;
    }

    const uint replacesId = m_notifIds.value(coalesceKey, 0);
    QVariantMap hints{
        {QStringLiteral("urgency"), urgency},
        {QStringLiteral("category"), QStringLiteral("device")}
    };
    if (!desktopEntry.isEmpty()) {
        hints.insert(QStringLiteral("desktop-entry"), desktopEntry);
    }

    const uint newId = m_backend->Notify(appName, replacesId, iconName, summary, body, actions, hints, 5000);
    if (!coalesceKey.isEmpty() && newId > 0) {
        m_notifIds.insert(coalesceKey, newId);
    }
}

void SystemEventMonitor::onUDisksInterfacesAdded(const QDBusObjectPath &path, const QVariantMap &interfaces)
{
    const QString objPath = path.path();
    if (!interfaces.contains(QStringLiteral("org.freedesktop.UDisks2.Drive"))) {
        return;
    }

    const QVariantMap driveProps = unwrapDBusVariantMap(interfaces.value(QStringLiteral("org.freedesktop.UDisks2.Drive")));
    const bool removable = driveProps.value(QStringLiteral("Removable")).toBool();
    const QString bus = driveProps.value(QStringLiteral("ConnectionBus")).toString().toLower();
    if (!removable && bus != QStringLiteral("usb") && bus != QStringLiteral("sdio")) {
        return;
    }

    const QString vendor = driveProps.value(QStringLiteral("Vendor")).toString().trimmed();
    const QString model = driveProps.value(QStringLiteral("Model")).toString().trimmed();
    const qulonglong sizeBytes = driveProps.value(QStringLiteral("Size")).toULongLong();

    QString label = QString(vendor + QLatin1Char(' ') + model).trimmed();
    if (label.isEmpty()) {
        label = tr("Périphérique USB");
    }
    m_usbDriveLabels.insert(objPath, label);

    const QString sizeStr = sizeBytes > 0 ? formatByteSize(sizeBytes) : QString();
    const QString body = sizeStr.isEmpty() ? label : QStringLiteral("%1 (%2)").arg(label, sizeStr);

    emitSystemNotification(QStringLiteral("usb:") + objPath,
                           tr("Périphériques"),
                           QStringLiteral("drive-removable-media-usb"),
                           tr("Périphérique branché"),
                           body,
                           1,
                           QStringLiteral("pcmanfm-qt.desktop"));
}

void SystemEventMonitor::onUDisksInterfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces)
{
    const QString objPath = path.path();
    if (!interfaces.contains(QStringLiteral("org.freedesktop.UDisks2.Drive"))) {
        return;
    }
    const QString label = m_usbDriveLabels.take(objPath);
    if (label.isEmpty()) {
        return;
    }

    emitSystemNotification(QStringLiteral("usb:") + objPath,
                           tr("Périphériques"),
                           QStringLiteral("drive-removable-media-usb"),
                           tr("Périphérique retiré"),
                           label,
                           0);
}

void SystemEventMonitor::onBluezPropertiesChanged(const QString &interfaceName,
                                                  const QVariantMap &changedProps,
                                                  const QStringList &invalidatedProps,
                                                  const QDBusMessage &msg)
{
    Q_UNUSED(invalidatedProps)
    if (interfaceName != QStringLiteral("org.bluez.Device1")) {
        return;
    }
    if (!changedProps.contains(QStringLiteral("Connected"))) {
        return;
    }

    const bool connected = changedProps.value(QStringLiteral("Connected")).toBool();
    const QString devPath = msg.path();

    QString deviceName;
    QDBusInterface devIface(QStringLiteral("org.bluez"),
                            devPath,
                            QStringLiteral("org.bluez.Device1"),
                            QDBusConnection::systemBus());
    if (devIface.isValid()) {
        deviceName = devIface.property("Alias").toString().trimmed();
        if (deviceName.isEmpty()) {
            deviceName = devIface.property("Name").toString().trimmed();
        }
    }
    if (deviceName.isEmpty()) {
        deviceName = tr("Appareil Bluetooth");
    }

    emitSystemNotification(QStringLiteral("bt:") + devPath,
                           tr("Bluetooth"),
                           connected ? QStringLiteral("bluetooth-active") : QStringLiteral("bluetooth-disabled"),
                           connected ? tr("Bluetooth connecté") : tr("Bluetooth déconnecté"),
                           deviceName,
                           connected ? 1 : 0);
}

void SystemEventMonitor::onNetworkStateChanged(uint state)
{
    const bool wasConnected = (m_lastNetworkState >= NM_STATE_CONNECTED_LOCAL);
    const bool isConnected = (state >= NM_STATE_CONNECTED_GLOBAL);
    const bool isDisconnected = (state == NM_STATE_DISCONNECTED);

    // Ignore intermediate states (connecting/disconnecting) to avoid noisy notifications.
    if (m_lastNetworkState == 0) {
        m_lastNetworkState = state;
        return;
    }

    if (isConnected && !wasConnected) {
        m_lastNetworkState = state;
        emitSystemNotification(QStringLiteral("network"),
                               tr("Réseau"),
                               QStringLiteral("network-wired-symbolic"),
                               tr("Connexion rétablie"),
                               tr("Accès Internet actif."),
                               0);
    } else if (isDisconnected && wasConnected) {
        m_lastNetworkState = state;
        emitSystemNotification(QStringLiteral("network"),
                               tr("Réseau"),
                               QStringLiteral("network-offline-symbolic"),
                               tr("Réseau déconnecté"),
                               tr("Aucune connexion réseau active."),
                               1);
    } else if (state == NM_STATE_CONNECTED_SITE || state == NM_STATE_CONNECTED_LOCAL) {
        m_lastNetworkState = state;
    }
}

void SystemEventMonitor::onUPowerPropertiesChanged(const QString &interfaceName,
                                                   const QVariantMap &changedProps,
                                                   const QStringList &invalidatedProps)
{
    Q_UNUSED(invalidatedProps)
    if (!m_hasBattery || interfaceName != QStringLiteral("org.freedesktop.UPower.Device")) {
        return;
    }

    QDBusInterface up(QStringLiteral("org.freedesktop.UPower"),
                      QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice"),
                      QStringLiteral("org.freedesktop.UPower.Device"),
                      QDBusConnection::systemBus());
    if (!up.isValid()) {
        return;
    }

    const uint state = changedProps.contains(QStringLiteral("State"))
        ? changedProps.value(QStringLiteral("State")).toUInt()
        : up.property("State").toUInt();
    const int pct = qRound(changedProps.contains(QStringLiteral("Percentage"))
                               ? changedProps.value(QStringLiteral("Percentage")).toDouble()
                               : up.property("Percentage").toDouble());

    if (state == UPOWER_STATE_CHARGING && m_lastPowerState != UPOWER_STATE_CHARGING) {
        m_lastPowerState = state;
        m_lastBatteryAlertTier = 0;
        emitSystemNotification(QStringLiteral("power"),
                               tr("Alimentation"),
                               QStringLiteral("battery-good-charging"),
                               tr("Alimentation branchée"),
                               tr("Batterie en charge (%1 %).").arg(pct),
                               0);
        return;
    }

    if (state == UPOWER_STATE_FULLY_CHARGED && m_lastPowerState != UPOWER_STATE_FULLY_CHARGED) {
        m_lastPowerState = state;
        m_lastBatteryAlertTier = 0;
        emitSystemNotification(QStringLiteral("power"),
                               tr("Alimentation"),
                               QStringLiteral("battery-full-charged"),
                               tr("Batterie chargée"),
                               tr("Charge complète (100 %)."),
                               0);
        return;
    }

    m_lastPowerState = state;
    if (state == UPOWER_STATE_DISCHARGING) {
        if (pct <= 10 && m_lastBatteryAlertTier < 2) {
            m_lastBatteryAlertTier = 2;
            emitSystemNotification(QStringLiteral("power"),
                                   tr("Alimentation"),
                                   QStringLiteral("battery-caution"),
                                   tr("Batterie critique (%1 %)").arg(pct),
                                   tr("Branchez le chargeur immédiatement."),
                                   2);
        } else if (pct <= 20 && pct > 10 && m_lastBatteryAlertTier < 1) {
            m_lastBatteryAlertTier = 1;
            emitSystemNotification(QStringLiteral("power"),
                                   tr("Alimentation"),
                                   QStringLiteral("battery-low"),
                                   tr("Batterie faible (%1 %)").arg(pct),
                                   tr("Pensez à brancher votre alimentation."),
                                   1);
        }
    }
}

void SystemEventMonitor::checkUpdatesNow()
{
    if (m_updateCheckRunning) {
        return;
    }

    const QString dnfBin = QStandardPaths::findExecutable(QStringLiteral("dnf"));
    const QString flatpakBin = QStandardPaths::findExecutable(QStringLiteral("flatpak"));
    if (dnfBin.isEmpty() && flatpakBin.isEmpty()) {
        return;
    }

    m_updateCheckRunning = true;
    m_dnfUpdateCount = 0;
    m_flatpakUpdateCount = 0;
    m_pendingUpdateChecks = 0;

    if (!dnfBin.isEmpty()) {
        ++m_pendingUpdateChecks;
        auto *dnfProc = new QProcess(this);
        connect(dnfProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, [this, dnfProc](int exitCode, QProcess::ExitStatus) {
            const QString out = QString::fromUtf8(dnfProc->readAllStandardOutput());
            dnfProc->deleteLater();
            // dnf check-update exits 100 when updates are available, 0 when up to date.
            if (exitCode == 100) {
                m_dnfUpdateCount = parseDnfCheckUpdateCount(out);
            }
            finishUpdateCheck();
        });
        // finished() is never emitted when the program cannot start: release the slot, or the
        // check would stay "running" forever and no later check could run.
        connect(dnfProc, &QProcess::errorOccurred, this, [this, dnfProc](QProcess::ProcessError err) {
            if (err == QProcess::FailedToStart) {
                dnfProc->deleteLater();
                finishUpdateCheck();
            }
        });
        // A hung package manager (offline mirror, locked database) must not block checks.
        QTimer::singleShot(3 * 60 * 1000, dnfProc, [dnfProc]() {
            if (dnfProc->state() != QProcess::NotRunning) {
                dnfProc->kill();
            }
        });
        dnfProc->start(dnfBin, {QStringLiteral("check-update"), QStringLiteral("-q")});
    }

    if (!flatpakBin.isEmpty()) {
        ++m_pendingUpdateChecks;
        auto *fpProc = new QProcess(this);
        connect(fpProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, [this, fpProc](int exitCode, QProcess::ExitStatus) {
            const QString out = QString::fromUtf8(fpProc->readAllStandardOutput());
            fpProc->deleteLater();
            if (exitCode == 0) {
                m_flatpakUpdateCount = parseFlatpakUpdateCount(out);
            }
            finishUpdateCheck();
        });
        // finished() is never emitted when the program cannot start: release the slot, or the
        // check would stay "running" forever and no later check could run.
        connect(fpProc, &QProcess::errorOccurred, this, [this, fpProc](QProcess::ProcessError err) {
            if (err == QProcess::FailedToStart) {
                fpProc->deleteLater();
                finishUpdateCheck();
            }
        });
        // A hung package manager (offline mirror, locked database) must not block checks.
        QTimer::singleShot(3 * 60 * 1000, fpProc, [fpProc]() {
            if (fpProc->state() != QProcess::NotRunning) {
                fpProc->kill();
            }
        });
        fpProc->start(flatpakBin, {QStringLiteral("remote-ls"), QStringLiteral("--updates"), QStringLiteral("--columns=application")});
    }
}

void SystemEventMonitor::finishUpdateCheck()
{
    if (--m_pendingUpdateChecks > 0) {
        return;
    }
    m_updateCheckRunning = false;

    const int total = m_dnfUpdateCount + m_flatpakUpdateCount;
    if (total <= 0) {
        return;
    }

    QStringList parts;
    if (m_dnfUpdateCount > 0) {
        parts << tr("%1 paquet(s) Fedora").arg(m_dnfUpdateCount);
    }
    if (m_flatpakUpdateCount > 0) {
        parts << tr("%1 application(s) Flatpak").arg(m_flatpakUpdateCount);
    }

    emitSystemNotification(QStringLiteral("system-updates"),
                           tr("Mises à jour système"),
                           QStringLiteral("system-software-update"),
                           tr("%1 mise(s) à jour disponible(s)").arg(total),
                           parts.join(QStringLiteral(" · ")),
                           1,
                           QStringLiteral("aether-store.desktop"),
                           {QStringLiteral("open-store"), tr("Ouvrir la Logithèque")});
}

int SystemEventMonitor::parseDnfCheckUpdateCount(const QString &output)
{
    int count = 0;
    const QStringList lines = output.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        // Stop at Obsoleting Packages / Security section headers if any
        if (line.startsWith(QStringLiteral("Obsoleting "), Qt::CaseInsensitive)
            || line.startsWith(QStringLiteral("Security:"), Qt::CaseInsensitive)
            || line.startsWith(QStringLiteral("Last metadata "), Qt::CaseInsensitive)) {
            continue;
        }
        // Standard dnf check-update package lines have 3 columns: name.arch  version  repo
        const QStringList cols = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (cols.size() >= 3 && cols.at(0).contains(QLatin1Char('.'))) {
            ++count;
        }
    }
    return count;
}

int SystemEventMonitor::parseFlatpakUpdateCount(const QString &output)
{
    int count = 0;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.compare(QStringLiteral("Application ID"), Qt::CaseInsensitive) == 0) {
            continue;
        }
        ++count;
    }
    return count;
}

QString SystemEventMonitor::formatByteSize(qulonglong bytes)
{
    constexpr double kb = 1024.0;
    constexpr double mb = kb * 1024.0;
    constexpr double gb = mb * 1024.0;
    constexpr double tb = gb * 1024.0;
    if (bytes >= tb) {
        return QString::number(double(bytes) / tb, 'f', 1) + QStringLiteral(" To");
    }
    if (bytes >= gb) {
        return QString::number(double(bytes) / gb, 'f', 1) + QStringLiteral(" Go");
    }
    if (bytes >= mb) {
        return QString::number(double(bytes) / mb, 'f', 0) + QStringLiteral(" Mo");
    }
    return QString::number(qMax<qulonglong>(1, bytes / 1024)) + QStringLiteral(" Ko");
}
