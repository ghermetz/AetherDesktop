#pragma once

#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantMap>
#include <QtGlobal>

class SystemTrayBackend;

/**
 * @brief Listens to native Linux system events (D-Bus + async update checks) and forwards
 *        concise, coalesced notifications to SystemTrayBackend without flooding the user.
 *
 * Monitored sources:
 * - Fedora (dnf) & Flatpak updates (45 s after session start, then every 6 hours, or on demand)
 * - USB / removable drives plugged or removed (org.freedesktop.UDisks2)
 * - Bluetooth devices connected or disconnected (org.bluez)
 * - Network online / offline transitions (org.freedesktop.NetworkManager)
 * - Battery low / critical / charging thresholds when a battery is present (org.freedesktop.UPower)
 */
class Q_DECL_EXPORT SystemEventMonitor : public QObject
{
    Q_OBJECT

public:
    explicit SystemEventMonitor(SystemTrayBackend *backend, QObject *parent = nullptr);

    void start();
    void checkUpdatesNow();

    /// Pure helpers exposed for unit testing.
    static int parseDnfCheckUpdateCount(const QString &output);
    static int parseFlatpakUpdateCount(const QString &output);
    static QString formatByteSize(qulonglong bytes);

private Q_SLOTS:
    void onUDisksInterfacesAdded(const QDBusObjectPath &path, const QVariantMap &interfaces);
    void onUDisksInterfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces);
    void onBluezPropertiesChanged(const QString &interfaceName,
                                  const QVariantMap &changedProps,
                                  const QStringList &invalidatedProps,
                                  const QDBusMessage &msg);
    void onNetworkStateChanged(uint state);
    void onUPowerPropertiesChanged(const QString &interfaceName,
                                   const QVariantMap &changedProps,
                                   const QStringList &invalidatedProps);

private:
    void emitSystemNotification(const QString &coalesceKey,
                                const QString &appName,
                                const QString &iconName,
                                const QString &summary,
                                const QString &body,
                                int urgency = 1,
                                const QString &desktopEntry = QString(),
                                const QStringList &actions = {});
    void finishUpdateCheck();

    SystemTrayBackend *m_backend = nullptr;
    bool m_started = false;

    // Coalescing map: category or device key -> last notification id (prevents spam/duplicates)
    QHash<QString, uint> m_notifIds;

    // UDisks2 known removable drives (objectPath -> human label)
    QHash<QString, QString> m_usbDriveLabels;

    // NetworkManager previous state (0 = unknown/startup, suppresses initial boot notification)
    uint m_lastNetworkState = 0;

    // UPower battery state tracking
    bool m_hasBattery = false;
    int m_lastBatteryAlertTier = 0; // 0=ok, 1=low(<=20%), 2=critical(<=10%)
    uint m_lastPowerState = 0;

    // Async update check state (dnf + flatpak)
    QTimer m_updateTimer;
    bool m_updateCheckRunning = false;
    int m_pendingUpdateChecks = 0;
    int m_dnfUpdateCount = 0;
    int m_flatpakUpdateCount = 0;
};
