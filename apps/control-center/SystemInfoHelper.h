#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

/**
 * @brief Provides live OS, hardware, display, network, and audio info for aether-settings.
 */
class SystemInfoHelper : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString osName READ osName CONSTANT)
    Q_PROPERTY(QString kernelVersion READ kernelVersion CONSTANT)
    Q_PROPERTY(QString cpuModel READ cpuModel CONSTANT)
    Q_PROPERTY(QString memoryTotal READ memoryTotal CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    Q_PROPERTY(QString sessionType READ sessionType CONSTANT)
    Q_PROPERTY(QVariantList displays READ displays NOTIFY displaysChanged)
    Q_PROPERTY(QVariantList networkInterfaces READ networkInterfaces NOTIFY networkInterfacesChanged)

    // Power profile (tuned-ppd / power-profiles-daemon via org.freedesktop.UPower.PowerProfiles)
    Q_PROPERTY(QString powerProfile READ powerProfile NOTIFY powerProfileChanged)
    Q_PROPERTY(QStringList availablePowerProfiles READ availablePowerProfiles NOTIFY powerProfileChanged)

    // Mouse & Touchpad (~/.config/kcminputrc + KWin reconfigure)
    Q_PROPERTY(double pointerSpeed READ pointerSpeed NOTIFY inputSettingsChanged)
    Q_PROPERTY(bool pointerFlatProfile READ pointerFlatProfile NOTIFY inputSettingsChanged)
    Q_PROPERTY(bool naturalScroll READ naturalScroll NOTIFY inputSettingsChanged)
    Q_PROPERTY(bool leftHanded READ leftHanded NOTIFY inputSettingsChanged)
    Q_PROPERTY(bool touchpadTapToClick READ touchpadTapToClick NOTIFY inputSettingsChanged)

    // Autostart (~/.config/autostart/*.desktop)
    Q_PROPERTY(QVariantList autostartApps READ autostartApps NOTIFY autostartChanged)

    // Default applications (xdg-settings / xdg-mime)
    Q_PROPERTY(QString defaultBrowser READ defaultBrowser NOTIFY defaultAppsChanged)
    Q_PROPERTY(QString defaultFileManager READ defaultFileManager NOTIFY defaultAppsChanged)
    Q_PROPERTY(QString defaultTextEditor READ defaultTextEditor NOTIFY defaultAppsChanged)

    // Users, Security & Firewall
    Q_PROPERTY(QString currentUser READ currentUser CONSTANT)
    Q_PROPERTY(QString userShell READ userShell CONSTANT)
    Q_PROPERTY(QString selinuxStatus READ selinuxStatus NOTIFY securityInfoChanged)
    Q_PROPERTY(QString firewallStatus READ firewallStatus NOTIFY securityInfoChanged)

    // Storage volumes (QStorageInfo)
    Q_PROPERTY(QVariantList storageVolumes READ storageVolumes NOTIFY storageChanged)

public:
    explicit SystemInfoHelper(QObject *parent = nullptr);

    QString osName() const;
    QString kernelVersion() const;
    QString cpuModel() const;
    QString memoryTotal() const;
    QString qtVersion() const;
    QString sessionType() const;
    QVariantList displays() const;
    QVariantList networkInterfaces() const;

    QString powerProfile() const { return m_powerProfile; }
    QStringList availablePowerProfiles() const { return m_availablePowerProfiles; }

    double pointerSpeed() const { return m_pointerSpeed; }
    bool pointerFlatProfile() const { return m_pointerFlatProfile; }
    bool naturalScroll() const { return m_naturalScroll; }
    bool leftHanded() const { return m_leftHanded; }
    bool touchpadTapToClick() const { return m_touchpadTapToClick; }

    QVariantList autostartApps() const { return m_autostartApps; }

    QString defaultBrowser() const { return m_defaultBrowser; }
    QString defaultFileManager() const { return m_defaultFileManager; }
    QString defaultTextEditor() const { return m_defaultTextEditor; }

    QString currentUser() const;
    QString userShell() const;
    QString selinuxStatus() const { return m_selinuxStatus; }
    QString firewallStatus() const { return m_firewallStatus; }

    QVariantList storageVolumes() const { return m_storageVolumes; }

    Q_INVOKABLE void refreshDisplays();
    Q_INVOKABLE void setPrimaryDisplay(const QString &name);
    Q_INVOKABLE void moveDisplay(const QString &name, int delta);
    Q_INVOKABLE void applyDisplayPositions(const QVariantList &positions);
    Q_INVOKABLE void setDisplayScale(const QString &name, double scale);
    Q_INVOKABLE void refreshNetwork();
    Q_INVOKABLE void setAudioVolume(int percent);

    Q_INVOKABLE void refreshPowerProfile();
    Q_INVOKABLE void setPowerProfile(const QString &profile);

    Q_INVOKABLE void refreshInputSettings();
    Q_INVOKABLE void applyInputSettings(double speed, bool flatProfile, bool naturalScroll, bool leftHanded, bool tapToClick);

    Q_INVOKABLE void refreshAutostart();
    Q_INVOKABLE void setAutostartEnabled(const QString &fileName, bool enabled);
    Q_INVOKABLE bool addAutostartApp(const QString &desktopId);
    Q_INVOKABLE void removeAutostartApp(const QString &fileName);

    Q_INVOKABLE void refreshDefaultApps();
    Q_INVOKABLE void setDefaultBrowser(const QString &desktopId);
    Q_INVOKABLE void setDefaultFileManager(const QString &desktopId);
    Q_INVOKABLE void setDefaultTextEditor(const QString &desktopId);

    Q_INVOKABLE void refreshSecurityInfo();
    Q_INVOKABLE void refreshStorage();

Q_SIGNALS:
    void displaysChanged();
    void networkInterfacesChanged();
    void powerProfileChanged();
    void inputSettingsChanged();
    void autostartChanged();
    void defaultAppsChanged();
    void securityInfoChanged();
    void storageChanged();

private:
    bool isKnownDisplay(const QString &name) const;
    static QString readCpuModel();
    static QString readMemoryTotal();

    QString m_cpuModel;
    QString m_memoryTotal;
    QVariantList m_displays;
    QVariantList m_networkInterfaces;

    QString m_powerProfile = QStringLiteral("balanced");
    QStringList m_availablePowerProfiles = {QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance")};

    double m_pointerSpeed = 0.0;
    bool m_pointerFlatProfile = false;
    bool m_naturalScroll = false;
    bool m_leftHanded = false;
    bool m_touchpadTapToClick = true;

    QVariantList m_autostartApps;

    QString m_defaultBrowser;
    QString m_defaultFileManager;
    QString m_defaultTextEditor;

    QString m_selinuxStatus = QStringLiteral("Inconnu");
    QString m_firewallStatus = QStringLiteral("Inconnu");

    QVariantList m_storageVolumes;
};
