#include "SystemInfoHelper.h"

#include <QFile>
#include <QGuiApplication>
#include <QNetworkInterface>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QStandardPaths>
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

void SystemInfoHelper::setPrimaryDisplay(const QString &name)
{
    const QString kscreen = QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor"));
    if (kscreen.isEmpty() || name.isEmpty()) return;
    QProcess::execute(kscreen, {QStringLiteral("output.%1.primary").arg(name)});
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
    QProcess::execute(kscreen, args);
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
        if (name.isEmpty()) continue;
        const int x = qMax(0, m.value(QStringLiteral("x")).toInt() - minX);
        const int y = qMax(0, m.value(QStringLiteral("y")).toInt() - minY);
        args << QStringLiteral("output.%1.position.%2,%3").arg(name).arg(x).arg(y);
    }
    if (!args.isEmpty()) {
        QProcess::execute(kscreen, args);
        refreshDisplays();
    }
}

void SystemInfoHelper::setDisplayScale(const QString &name, double scale)
{
    const QString kscreen = QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor"));
    if (kscreen.isEmpty() || name.isEmpty()) return;
    QProcess::execute(kscreen, {QStringLiteral("output.%1.scale.%2").arg(name).arg(scale, 0, 'f', 2)});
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
