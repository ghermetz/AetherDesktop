#include "SystemInfoHelper.h"
#include "AppIdentity.h"
#include "DesktopEntryLocale.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QNetworkInterface>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QTextStream>
#include <QVariantMap>
#include <algorithm>

SystemInfoHelper::SystemInfoHelper(QObject *parent)
    : QObject(parent)
    , m_cpuModel(readCpuModel())
    , m_memoryTotal(readMemoryTotal())
{
    refreshDisplays();
    refreshNetwork();
    refreshPowerProfile();
    refreshInputSettings();
    refreshStorage();
    if (qApp) {
        connect(qApp, &QGuiApplication::screenAdded, this, &SystemInfoHelper::refreshDisplays);
        connect(qApp, &QGuiApplication::screenRemoved, this, &SystemInfoHelper::refreshDisplays);
    }
}

QString SystemInfoHelper::osName() const { return QSysInfo::prettyProductName(); }
QString SystemInfoHelper::kernelVersion() const { return QSysInfo::kernelVersion(); }
QString SystemInfoHelper::cpuModel() const { return m_cpuModel; }
QString SystemInfoHelper::memoryTotal() const { return m_memoryTotal; }
QString SystemInfoHelper::qtVersion() const { return QString::fromLatin1(qVersion()); }

QString SystemInfoHelper::sessionType() const
{
    const QString platform = QGuiApplication::platformName();
    return platform.isEmpty() ? QStringLiteral("wayland") : platform;
}

QVariantList SystemInfoHelper::displays() const { return m_displays; }
QVariantList SystemInfoHelper::networkInterfaces() const { return m_networkInterfaces; }

void SystemInfoHelper::refreshDisplays()
{
    m_displays.clear();
    const QScreen *primary = QGuiApplication::primaryScreen();
    const auto screens = QGuiApplication::screens();
    for (const QScreen *screen : screens) {
        const QRect geo = screen->geometry();
        m_displays.append(QVariantMap{
            {QStringLiteral("name"), screen->name()},
            {QStringLiteral("x"), geo.x()},
            {QStringLiteral("y"), geo.y()},
            {QStringLiteral("width"), geo.width()},
            {QStringLiteral("height"), geo.height()},
            {QStringLiteral("primary"), screen == primary},
            {QStringLiteral("resolution"), QStringLiteral("%1 × %2").arg(geo.width()).arg(geo.height())},
            {QStringLiteral("refreshRate"), QStringLiteral("%1 Hz").arg(qRound(screen->refreshRate()))},
            {QStringLiteral("scale"), QStringLiteral("%1 %").arg(qRound(screen->devicePixelRatio() * 100))},
            {QStringLiteral("scaleFactor"), screen->devicePixelRatio()}
        });
    }

    // Also cross-check priority 1 from kscreen-doctor if available
    const QString kscreen = QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor"));
    if (!kscreen.isEmpty()) {
        QProcess proc;
        proc.start(kscreen, {QStringLiteral("-o")});
        if (proc.waitForFinished(1500)) {
            const QString out = QString::fromUtf8(proc.readAllStandardOutput());
            QString currentOut;
            QString primaryOut;
            QMap<QString, QRect> geometries;
            const QRegularExpression outRe(QStringLiteral("^Output:\\s+\\d+\\s+(\\S+)"));
            const QRegularExpression geoRe(QStringLiteral("Geometry:\\s+(\\d+),(\\d+)\\s+(\\d+)x(\\d+)"));
            for (const QString &rawLine : out.split(QLatin1Char('\n'))) {
                const QString line = rawLine.trimmed();
                const QRegularExpressionMatch om = outRe.match(line);
                if (om.hasMatch()) {
                    currentOut = om.captured(1);
                    continue;
                }
                if (!currentOut.isEmpty() && line == QStringLiteral("priority 1")) {
                    primaryOut = currentOut;
                }
                const QRegularExpressionMatch gm = geoRe.match(line);
                if (!currentOut.isEmpty() && gm.hasMatch()) {
                    geometries.insert(currentOut, QRect(gm.captured(1).toInt(), gm.captured(2).toInt(),
                                                        gm.captured(3).toInt(), gm.captured(4).toInt()));
                }
            }
            for (int i = 0; i < m_displays.size(); ++i) {
                QVariantMap map = m_displays.at(i).toMap();
                const QString name = map.value(QStringLiteral("name")).toString();
                if (!primaryOut.isEmpty()) {
                    map.insert(QStringLiteral("primary"), name == primaryOut);
                }
                if (geometries.contains(name)) {
                    const QRect g = geometries.value(name);
                    map.insert(QStringLiteral("x"), g.x());
                    map.insert(QStringLiteral("y"), g.y());
                    map.insert(QStringLiteral("width"), g.width());
                    map.insert(QStringLiteral("height"), g.height());
                    map.insert(QStringLiteral("resolution"), QStringLiteral("%1 × %2").arg(g.width()).arg(g.height()));
                }
                m_displays[i] = map;
            }
        }
    }

    std::sort(m_displays.begin(), m_displays.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("x")).toInt() < b.toMap().value(QStringLiteral("x")).toInt();
    });

    Q_EMIT displaysChanged();
}

// kscreen-doctor can hang on a broken output: never wait for it without a limit.
bool SystemInfoHelper::isKnownDisplay(const QString &name) const
{
    for (const QVariant &v : m_displays) {
        if (v.toMap().value(QStringLiteral("name")).toString() == name) return !name.isEmpty();
    }
    return false;
}

static void runKscreen(const QString &kscreen, const QStringList &args)
{
    QProcess proc;
    proc.start(kscreen, args);
    if (!proc.waitForFinished(8000)) {
        proc.kill();
        proc.waitForFinished(1000);
    }
}

void SystemInfoHelper::setPrimaryDisplay(const QString &name)
{
    const QString kscreen = QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor"));
    if (kscreen.isEmpty() || !isKnownDisplay(name)) return;
    runKscreen(kscreen, {QStringLiteral("output.%1.primary").arg(name)});
    refreshDisplays();
}

void SystemInfoHelper::moveDisplay(const QString &name, int delta)
{
    const QString kscreen = QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor"));
    if (kscreen.isEmpty() || name.isEmpty() || m_displays.size() < 2) return;

    int idx = -1;
    for (int i = 0; i < m_displays.size(); ++i) {
        if (m_displays.at(i).toMap().value(QStringLiteral("name")).toString() == name) {
            idx = i;
            break;
        }
    }
    const int target = idx + delta;
    if (idx < 0 || target < 0 || target >= m_displays.size()) return;

    QVariantList reordered = m_displays;
    reordered.swapItemsAt(idx, target);

    QStringList args;
    int curX = 0;
    for (const QVariant &v : reordered) {
        const QVariantMap m = v.toMap();
        const QString outName = m.value(QStringLiteral("name")).toString();
        const int w = m.value(QStringLiteral("width")).toInt();
        args << QStringLiteral("output.%1.position.%2,0").arg(outName).arg(curX);
        curX += qMax(640, w);
    }
    runKscreen(kscreen, args);
    refreshDisplays();
}

void SystemInfoHelper::applyDisplayPositions(const QVariantList &positions)
{
    const QString kscreen = QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor"));
    if (kscreen.isEmpty() || positions.isEmpty()) return;

    int minX = INT_MAX;
    int minY = INT_MAX;
    for (const QVariant &v : positions) {
        const QVariantMap m = v.toMap();
        minX = qMin(minX, m.value(QStringLiteral("x")).toInt());
        minY = qMin(minY, m.value(QStringLiteral("y")).toInt());
    }

    QStringList args;
    for (const QVariant &v : positions) {
        const QVariantMap m = v.toMap();
        const QString name = m.value(QStringLiteral("name")).toString();
        if (!isKnownDisplay(name)) continue;
        const int x = qMax(0, m.value(QStringLiteral("x")).toInt() - minX);
        const int y = qMax(0, m.value(QStringLiteral("y")).toInt() - minY);
        args << QStringLiteral("output.%1.position.%2,%3").arg(name).arg(x).arg(y);
    }
    if (!args.isEmpty()) {
        runKscreen(kscreen, args);
        refreshDisplays();
    }
}

void SystemInfoHelper::setDisplayScale(const QString &name, double scale)
{
    const QString kscreen = QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor"));
    if (kscreen.isEmpty() || !isKnownDisplay(name)) return;
    const double bounded = qBound(0.5, scale, 4.0);
    runKscreen(kscreen, {QStringLiteral("output.%1.scale.%2").arg(name).arg(bounded, 0, 'f', 2)});
    refreshDisplays();
}

void SystemInfoHelper::refreshNetwork()
{
    m_networkInterfaces.clear();
    const auto ifaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &iface : ifaces) {
        if (iface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }
        QString ip;
        for (const auto &entry : iface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                ip = entry.ip().toString();
                break;
            }
        }
        m_networkInterfaces.append(QVariantMap{
            {QStringLiteral("name"), iface.humanReadableName()},
            {QStringLiteral("up"), iface.flags().testFlag(QNetworkInterface::IsUp)},
            {QStringLiteral("ip"), ip.isEmpty() ? tr("Non connecté") : ip}
        });
    }
    Q_EMIT networkInterfacesChanged();
}

void SystemInfoHelper::setAudioVolume(int percent)
{
    const int clamped = qBound(0, percent, 100);
    const QString wpctl = QStandardPaths::findExecutable(QStringLiteral("wpctl"));
    if (!wpctl.isEmpty()) {
        const QString volArg = QString::number(clamped / 100.0, 'f', 2);
        QProcess::startDetached(wpctl, {QStringLiteral("set-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@"), volArg});
    }
}

QString SystemInfoHelper::readCpuModel()
{
    QFile f(QStringLiteral("/proc/cpuinfo"));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&f);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            if (line.startsWith(QStringLiteral("model name"))) {
                return line.section(QLatin1Char(':'), 1).trimmed();
            }
        }
    }
    return QSysInfo::currentCpuArchitecture();
}

QString SystemInfoHelper::readMemoryTotal()
{
    QFile f(QStringLiteral("/proc/meminfo"));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&f);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            if (line.startsWith(QStringLiteral("MemTotal:"))) {
                const qint64 kb = line.section(QLatin1Char(':'), 1).trimmed().section(QLatin1Char(' '), 0, 0).toLongLong();
                if (kb > 0) {
                    return QStringLiteral("%1 Go").arg(kb / (1024.0 * 1024.0), 0, 'f', 1);
                }
            }
        }
    }
    return QStringLiteral("Inconnu");
}

// ============================================================================
// Power Profile (tuned-ppd / power-profiles-daemon)
// ============================================================================
void SystemInfoHelper::refreshPowerProfile()
{
    QDBusInterface pp(QStringLiteral("org.freedesktop.UPower.PowerProfiles"),
                      QStringLiteral("/org/freedesktop/UPower/PowerProfiles"),
                      QStringLiteral("org.freedesktop.UPower.PowerProfiles"),
                      QDBusConnection::systemBus());
    if (pp.isValid()) {
        const QString active = pp.property("ActiveProfile").toString();
        if (!active.isEmpty()) {
            m_powerProfile = active;
        }
    }
    Q_EMIT powerProfileChanged();
}

void SystemInfoHelper::setPowerProfile(const QString &profile)
{
    if (profile.isEmpty()) return;
    QDBusInterface pp(QStringLiteral("org.freedesktop.UPower.PowerProfiles"),
                      QStringLiteral("/org/freedesktop/UPower/PowerProfiles"),
                      QStringLiteral("org.freedesktop.UPower.PowerProfiles"),
                      QDBusConnection::systemBus());
    if (pp.isValid() && pp.setProperty("ActiveProfile", profile)) {
        m_powerProfile = profile;
        Q_EMIT powerProfileChanged();
    }
}

// ============================================================================
// Mouse & Touchpad (~/.config/kcminputrc + KWin reconfigure)
// ============================================================================
void SystemInfoHelper::refreshInputSettings()
{
    const QString cfgPath = QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
                                .filePath(QStringLiteral("kcminputrc"));
    QSettings s(cfgPath, QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Mouse"));
    m_pointerSpeed = s.value(QStringLiteral("XLbInptPointerAcceleration"), 0.0).toDouble();
    m_pointerFlatProfile = s.value(QStringLiteral("XLbInptAccelProfileFlat"), false).toBool();
    m_naturalScroll = s.value(QStringLiteral("NaturalScroll"), false).toBool();
    m_leftHanded = s.value(QStringLiteral("XLbInptLeftHanded"), false).toBool();
    s.endGroup();

    s.beginGroup(QStringLiteral("Libinput"));
    m_touchpadTapToClick = s.value(QStringLiteral("TapToClick"), true).toBool();
    s.endGroup();
    Q_EMIT inputSettingsChanged();
}

void SystemInfoHelper::applyInputSettings(double speed, bool flatProfile, bool naturalScroll, bool leftHanded, bool tapToClick)
{
    m_pointerSpeed = qBound(-1.0, speed, 1.0);
    m_pointerFlatProfile = flatProfile;
    m_naturalScroll = naturalScroll;
    m_leftHanded = leftHanded;
    m_touchpadTapToClick = tapToClick;

    const QString cfgPath = QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
                                .filePath(QStringLiteral("kcminputrc"));
    QSettings s(cfgPath, QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Mouse"));
    s.setValue(QStringLiteral("XLbInptPointerAcceleration"), m_pointerSpeed);
    s.setValue(QStringLiteral("XLbInptAccelProfileFlat"), m_pointerFlatProfile);
    s.setValue(QStringLiteral("NaturalScroll"), m_naturalScroll);
    s.setValue(QStringLiteral("XLbInptLeftHanded"), m_leftHanded);
    s.endGroup();
    s.beginGroup(QStringLiteral("Libinput"));
    s.setValue(QStringLiteral("TapToClick"), m_touchpadTapToClick);
    s.endGroup();
    s.sync();

    // Ask KWin to reload kcminputrc immediately.
    QDBusInterface kwin(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"));
    if (kwin.isValid()) {
        kwin.asyncCall(QStringLiteral("reconfigure"));
    }
    Q_EMIT inputSettingsChanged();
}

// ============================================================================
// Autostart (~/.config/autostart/*.desktop)
// ============================================================================
static QString autostartDirPath()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
        .filePath(QStringLiteral("autostart"));
}

void SystemInfoHelper::refreshAutostart()
{
    m_autostartApps.clear();
    const QDir dir(autostartDirPath());
    if (dir.exists()) {
        const QFileInfoList files = dir.entryInfoList({QStringLiteral("*.desktop")}, QDir::Files, QDir::Name | QDir::IgnoreCase);
        for (const QFileInfo &fi : files) {
            QFile f(fi.absoluteFilePath());
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
            QTextStream in(&f);
            bool inEntry = false;
            bool hidden = false;
            QString name;
            QString comment;
            QString icon;
            QString exec;
            int nameRank = 0;
            int commentRank = 0;
            while (!in.atEnd()) {
                const QString line = in.readLine().trimmed();
                if (line.startsWith(QLatin1Char('['))) {
                    inEntry = (line == QStringLiteral("[Desktop Entry]"));
                    continue;
                }
                if (!inEntry) continue;
                const int eq = line.indexOf(QLatin1Char('='));
                const QString key = eq > 0 ? line.left(eq).trimmed() : QString();
                if (const int r = desktopEntryLocaleRank(key, QStringLiteral("Name")); r > nameRank) { nameRank = r; name = line.mid(eq + 1).trimmed(); }
                else if (line.startsWith(QStringLiteral("Name=")) && name.isEmpty()) name = line.mid(5).trimmed();
                else if (const int r = desktopEntryLocaleRank(key, QStringLiteral("Comment")); r > commentRank) { commentRank = r; comment = line.mid(eq + 1).trimmed(); }
                else if (line.startsWith(QStringLiteral("Comment=")) && comment.isEmpty()) comment = line.mid(8).trimmed();
                else if (line.startsWith(QStringLiteral("Icon="))) icon = line.mid(5).trimmed();
                else if (line.startsWith(QStringLiteral("Exec="))) exec = line.mid(5).trimmed();
                else if (line.startsWith(QStringLiteral("Hidden="))) hidden = (line.mid(7).trimmed().compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0);
            }
            m_autostartApps.append(QVariantMap{
                {QStringLiteral("fileName"), fi.fileName()},
                {QStringLiteral("name"), name.isEmpty() ? fi.completeBaseName() : name},
                {QStringLiteral("comment"), comment},
                {QStringLiteral("icon"), icon.isEmpty() ? QStringLiteral("application-x-executable") : icon},
                {QStringLiteral("enabled"), !hidden},
                {QStringLiteral("exec"), exec}
            });
        }
    }
    Q_EMIT autostartChanged();
}

void SystemInfoHelper::setAutostartEnabled(const QString &fileName, bool enabled)
{
    const QString path = QDir(autostartDirPath()).filePath(fileName);
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QStringList lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
    f.close();

    bool replaced = false;
    for (QString &line : lines) {
        if (line.trimmed().startsWith(QStringLiteral("Hidden="))) {
            line = enabled ? QStringLiteral("Hidden=false") : QStringLiteral("Hidden=true");
            replaced = true;
        }
    }
    if (!replaced) {
        lines.append(enabled ? QStringLiteral("Hidden=false") : QStringLiteral("Hidden=true"));
    }
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        f.write(lines.join(QLatin1Char('\n')).toUtf8());
        f.close();
    }
    refreshAutostart();
}

bool SystemInfoHelper::addAutostartApp(const QString &desktopId)
{
    QString fileName = desktopId.trimmed();
    if (fileName.isEmpty()) return false;
    if (!fileName.endsWith(QStringLiteral(".desktop"))) {
        fileName += QStringLiteral(".desktop");
    }

    QString srcPath;
    for (const QString &dir : AppIdentityIndex::defaultSearchDirs()) {
        const QString cand = QDir(dir).filePath(fileName);
        if (QFileInfo::exists(cand)) {
            srcPath = cand;
            break;
        }
    }
    if (srcPath.isEmpty()) return false;

    const QString dstDir = autostartDirPath();
    QDir().mkpath(dstDir);
    const QString dstPath = QDir(dstDir).filePath(fileName);
    QFile::remove(dstPath);
    if (!QFile::copy(srcPath, dstPath)) return false;
    setAutostartEnabled(fileName, true);
    return true;
}

void SystemInfoHelper::removeAutostartApp(const QString &fileName)
{
    QFile::remove(QDir(autostartDirPath()).filePath(fileName));
    refreshAutostart();
}

// ============================================================================
// Default Applications (xdg-settings / xdg-mime)
// ============================================================================
static QString runQuickCommand(const QString &program, const QStringList &args)
{
    const QString bin = QStandardPaths::findExecutable(program);
    if (bin.isEmpty()) return {};
    QProcess proc;
    proc.start(bin, args);
    if (!proc.waitForFinished(1500)) return {};
    return QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
}

void SystemInfoHelper::refreshDefaultApps()
{
    m_defaultBrowser = runQuickCommand(QStringLiteral("xdg-settings"), {QStringLiteral("get"), QStringLiteral("default-web-browser")});
    m_defaultFileManager = runQuickCommand(QStringLiteral("xdg-mime"), {QStringLiteral("query"), QStringLiteral("default"), QStringLiteral("inode/directory")});
    m_defaultTextEditor = runQuickCommand(QStringLiteral("xdg-mime"), {QStringLiteral("query"), QStringLiteral("default"), QStringLiteral("text/plain")});
    Q_EMIT defaultAppsChanged();
}

void SystemInfoHelper::setDefaultBrowser(const QString &desktopId)
{
    if (desktopId.isEmpty()) return;
    runQuickCommand(QStringLiteral("xdg-settings"), {QStringLiteral("set"), QStringLiteral("default-web-browser"), desktopId});
    refreshDefaultApps();
}

void SystemInfoHelper::setDefaultFileManager(const QString &desktopId)
{
    if (desktopId.isEmpty()) return;
    runQuickCommand(QStringLiteral("xdg-mime"), {QStringLiteral("default"), desktopId, QStringLiteral("inode/directory")});
    refreshDefaultApps();
}

void SystemInfoHelper::setDefaultTextEditor(const QString &desktopId)
{
    if (desktopId.isEmpty()) return;
    runQuickCommand(QStringLiteral("xdg-mime"), {QStringLiteral("default"), desktopId, QStringLiteral("text/plain")});
    refreshDefaultApps();
}

// ============================================================================
// Users, Security & Firewall (read-only status)
// ============================================================================
QString SystemInfoHelper::currentUser() const
{
    const QString u = qEnvironmentVariable("USER");
    return u.isEmpty() ? QStringLiteral("utilisateur") : u;
}

QString SystemInfoHelper::userShell() const
{
    const QString sh = qEnvironmentVariable("SHELL");
    return sh.isEmpty() ? QStringLiteral("/bin/bash") : sh;
}

void SystemInfoHelper::refreshSecurityInfo()
{
    const QString se = runQuickCommand(QStringLiteral("getenforce"), {});
    m_selinuxStatus = se.isEmpty() ? tr("Indisponible") : se;

    const QString fwState = runQuickCommand(QStringLiteral("firewall-cmd"), {QStringLiteral("--state")});
    const QString fwZone = runQuickCommand(QStringLiteral("firewall-cmd"), {QStringLiteral("--get-default-zone")});
    if (fwState == QStringLiteral("running")) {
        m_firewallStatus = fwZone.isEmpty() ? tr("Actif (firewalld)") : tr("Actif — zone %1").arg(fwZone);
    } else if (fwState.isEmpty()) {
        m_firewallStatus = tr("Non installé");
    } else {
        m_firewallStatus = tr("Inactif");
    }
    Q_EMIT securityInfoChanged();
}

// ============================================================================
// Storage & Disks (QStorageInfo)
// ============================================================================
static QString formatGiB(qint64 bytes)
{
    constexpr double gib = 1024.0 * 1024.0 * 1024.0;
    constexpr double tib = gib * 1024.0;
    if (bytes >= tib) {
        return QStringLiteral("%1 To").arg(bytes / tib, 0, 'f', 2);
    }
    return QStringLiteral("%1 Go").arg(bytes / gib, 0, 'f', 1);
}

void SystemInfoHelper::refreshStorage()
{
    m_storageVolumes.clear();
    QSet<QString> seenDevices;
    for (const QStorageInfo &vol : QStorageInfo::mountedVolumes()) {
        if (!vol.isValid() || !vol.isReady() || vol.bytesTotal() <= 0) continue;
        const QString fs = QString::fromLatin1(vol.fileSystemType());
        if (fs == QStringLiteral("tmpfs") || fs == QStringLiteral("devtmpfs")
            || fs == QStringLiteral("squashfs") || fs == QStringLiteral("overlay")
            || fs == QStringLiteral("efivarfs")) {
            continue;
        }
        const QString root = vol.rootPath();
        const QString devKey = QString::fromLatin1(vol.device()) + QLatin1Char('|') + root;
        if (seenDevices.contains(devKey)) continue;
        seenDevices.insert(devKey);

        const qint64 total = vol.bytesTotal();
        const qint64 freeBytes = vol.bytesAvailable();
        const qint64 used = qMax<qint64>(0, total - freeBytes);
        const double ratio = total > 0 ? double(used) / double(total) : 0.0;

        m_storageVolumes.append(QVariantMap{
            {QStringLiteral("mountPoint"), root},
            {QStringLiteral("name"), vol.displayName().isEmpty() ? root : vol.displayName()},
            {QStringLiteral("fsType"), fs},
            {QStringLiteral("totalLabel"), formatGiB(total)},
            {QStringLiteral("usedLabel"), formatGiB(used)},
            {QStringLiteral("freeLabel"), formatGiB(freeBytes)},
            {QStringLiteral("usedRatio"), qBound(0.0, ratio, 1.0)}
        });
    }
    Q_EMIT storageChanged();
}
