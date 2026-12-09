#pragma once

#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QFileSystemWatcher>
#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>

class SystemEventMonitor;

class StatusNotifierWatcherObj : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ registeredItems)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ isHostRegistered)
    Q_PROPERTY(int ProtocolVersion READ protocolVersion)

public:
    explicit StatusNotifierWatcherObj(QObject *parent = nullptr);

    QStringList registeredItems() const;
    bool isHostRegistered() const { return true; }
    int protocolVersion() const { return 0; }

    void addOrRefreshItem(const QString &key);
    void removeService(const QString &service);

public Q_SLOTS:
    Q_SCRIPTABLE void RegisterStatusNotifierItem(const QString &serviceOrPath, const QDBusMessage &msg);
    Q_SCRIPTABLE void RegisterStatusNotifierHost(const QString &service);

Q_SIGNALS:
    void StatusNotifierItemRegistered(const QString &service);
    void StatusNotifierItemUnregistered(const QString &service);
    void itemsChanged();

private:
    QStringList m_items; // "busService|/ObjectPath"
    QDBusServiceWatcher m_watcher;
};

/**
 * @brief Detects active network type (wired/wifi/offline), manages Wi-Fi, PipeWire audio, MPRIS media, and Freedesktop notifications.
 */
class SystemTrayBackend : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
    QML_ELEMENT

    Q_PROPERTY(QString networkType READ networkType NOTIFY networkChanged)
    Q_PROPERTY(QString networkIcon READ networkIcon NOTIFY networkChanged)
    Q_PROPERTY(QString networkLabel READ networkLabel NOTIFY networkChanged)
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY wifiEnabledChanged)
    Q_PROPERTY(QVariantList wifiNetworks READ wifiNetworks NOTIFY wifiNetworksChanged)

    Q_PROPERTY(QVariantList audioSinks READ audioSinks NOTIFY audioChanged)
    Q_PROPERTY(QVariantList audioSources READ audioSources NOTIFY audioChanged)
    Q_PROPERTY(int defaultVolume READ defaultVolume NOTIFY audioChanged)
    Q_PROPERTY(bool defaultMuted READ defaultMuted NOTIFY audioChanged)

    Q_PROPERTY(bool mediaAvailable READ mediaAvailable NOTIFY mediaChanged)
    Q_PROPERTY(QString mediaPlayer READ mediaPlayer NOTIFY mediaChanged)
    Q_PROPERTY(QString mediaTitle READ mediaTitle NOTIFY mediaChanged)
    Q_PROPERTY(QString mediaArtist READ mediaArtist NOTIFY mediaChanged)
    Q_PROPERTY(bool mediaPlaying READ mediaPlaying NOTIFY mediaChanged)

    Q_PROPERTY(QVariantList notifications READ notifications NOTIFY notificationsChanged)
    Q_PROPERTY(int notificationCount READ notificationCount NOTIFY notificationsChanged)
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY doNotDisturbChanged)
    Q_PROPERTY(int badgeRevision READ badgeRevision NOTIFY badgesChanged)
    Q_PROPERTY(QVariantList trayItems READ trayItems NOTIFY trayItemsChanged)

    Q_PROPERTY(bool bluetoothAvailable READ bluetoothAvailable NOTIFY bluetoothChanged)
    Q_PROPERTY(bool bluetoothEnabled READ bluetoothEnabled NOTIFY bluetoothChanged)
    Q_PROPERTY(bool bluetoothScanning READ bluetoothScanning NOTIFY bluetoothChanged)
    Q_PROPERTY(QVariantList bluetoothDevices READ bluetoothDevices NOTIFY bluetoothChanged)

public:
    explicit SystemTrayBackend(QObject *parent = nullptr);

    QString networkType() const;
    QString networkIcon() const;
    QString networkLabel() const;
    bool wifiEnabled() const;
    QVariantList wifiNetworks() const;

    QVariantList audioSinks() const;
    QVariantList audioSources() const;
    int defaultVolume() const;
    bool defaultMuted() const;

    bool mediaAvailable() const;
    QString mediaPlayer() const;
    QString mediaTitle() const;
    QString mediaArtist() const;
    bool mediaPlaying() const;

    QVariantList notifications() const;
    int notificationCount() const;
    bool doNotDisturb() const;
    void setDoNotDisturb(bool dnd);
    int badgeRevision() const;
    QVariantList trayItems() const;

    bool bluetoothAvailable() const;
    bool bluetoothEnabled() const;
    bool bluetoothScanning() const;
    QVariantList bluetoothDevices() const;

    Q_INVOKABLE void refreshNetwork();
    Q_INVOKABLE void scanWifi();
    Q_INVOKABLE void setWifiEnabled(bool enabled);
    Q_INVOKABLE void connectWifi(const QString &ssid);

    Q_INVOKABLE void refreshAudio();
    Q_INVOKABLE void setDefaultAudioDevice(int deviceId);
    Q_INVOKABLE void setDeviceVolume(int deviceId, int percent);
    Q_INVOKABLE void toggleDeviceMute(int deviceId);

    Q_INVOKABLE void refreshMedia();
    Q_INVOKABLE void mediaPlayPause();
    Q_INVOKABLE void mediaNext();
    Q_INVOKABLE void mediaPrevious();

    Q_INVOKABLE void startNotificationServer();
    Q_INVOKABLE void clearNotifications();
    Q_INVOKABLE void dismissNotification(uint id);
    /// True when the executable path is one of the Aether components (file name starts with "aether-").
    static bool isAetherExecutable(const QString &exePath);

    Q_INVOKABLE void invokeNotificationAction(uint id, const QString &actionKey);
    Q_INVOKABLE void checkSystemUpdates();
    Q_INVOKABLE int badgeCountForApp(const QString &appId, const QString &label, const QStringList &cmds = {}) const;

    Q_INVOKABLE void activateTrayItem(const QString &service, const QString &path, int x, int y);
    Q_INVOKABLE void contextMenuTrayItem(const QString &service, const QString &path, int x, int y);

    Q_INVOKABLE void refreshBluetooth();
    Q_INVOKABLE void setBluetoothEnabled(bool enabled);
    Q_INVOKABLE void scanBluetooth();
    Q_INVOKABLE void toggleBluetoothDevice(const QString &mac, bool currentlyConnected);

public Q_SLOTS:
    // org.freedesktop.Notifications D-Bus methods (Spec 1.2)
    Q_SCRIPTABLE QStringList GetCapabilities();
    Q_SCRIPTABLE void GetServerInformation(const QDBusMessage &msg);
    Q_SCRIPTABLE uint Notify(const QString &appName,
                             uint replacesId,
                             const QString &appIcon,
                             const QString &summary,
                             const QString &body,
                             const QStringList &actions,
                             const QVariantMap &hints,
                             int expireTimeout);
    Q_SCRIPTABLE void CloseNotification(uint id);
    // Aether-only extensions of the Notifications interface, used by the control panel. They are refused to
    // any other client (see isTrustedCaller): a sandboxed application may talk to this interface.
    Q_SCRIPTABLE void InvokeAction(uint id, const QString &actionKey, const QDBusMessage &msg);
    Q_SCRIPTABLE void CheckSystemUpdates(const QDBusMessage &msg);
    void onUnityLauncherUpdate(const QString &appUri, const QVariantMap &properties);

public:
    static QStringList serverInformation();
    static void parseWpctlAudio(const QString &output,
                                QVariantList &sinksOut,
                                QVariantList &sourcesOut,
                                int &defaultVolOut,
                                bool &defaultMutedOut);

Q_SIGNALS:
    void networkChanged();
    void wifiEnabledChanged();
    void wifiNetworksChanged();
    void audioChanged();
    void mediaChanged();
    void notificationsChanged();
    void doNotDisturbChanged();
    void bluetoothChanged();
    void badgesChanged();
    void trayItemsChanged();
    // org.freedesktop.Notifications D-Bus signals (Spec 1.2)
    Q_SCRIPTABLE void NotificationClosed(uint id, uint reason);
    Q_SCRIPTABLE void ActionInvoked(uint id, const QString &actionKey);

private Q_SLOTS:
    void scheduleTrayRefresh();

private:
    void performInvokeAction(uint id, const QString &actionKey);
    void loadNotifications();
    void saveNotifications();
    void refreshTrayItems();

    QString m_networkType = QStringLiteral("offline");
    QString m_networkIcon = QStringLiteral("network-offline");
    QString m_networkLabel = QStringLiteral("Hors ligne");
    bool m_wifiEnabled = false;
    QVariantList m_wifiNetworks;

    QVariantList m_audioSinks;
    QVariantList m_audioSources;
    int m_defaultVolume = 75;
    bool m_defaultMuted = false;

    QString m_mediaService;
    bool m_mediaAvailable = false;
    QString m_mediaPlayer;
    QString m_mediaTitle;
    QString m_mediaArtist;
    bool m_mediaPlaying = false;

    QString m_notifPath;
    QFileSystemWatcher m_notifWatcher;
    QVariantList m_notifications;
    bool m_doNotDisturb = false;
    bool m_isNotificationServer = false;
    uint m_nextNotifId = 1;
    QVariantMap m_unityBadges;
    int m_badgeRevision = 0;

    bool m_bluetoothAvailable = false;
    bool m_bluetoothEnabled = false;
    bool m_bluetoothScanning = false;
    QVariantList m_bluetoothDevices;

    StatusNotifierWatcherObj *m_sniWatcher = nullptr;
    SystemEventMonitor *m_eventMonitor = nullptr;
    QVariantList m_trayItems;
    bool m_trayRefreshScheduled = false;
};
