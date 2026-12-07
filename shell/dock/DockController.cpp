#include <QRegularExpression>
#include "DockController.h"

#include <LayerShellQt/Window>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QScreen>
#include <QSet>
#include <QTextStream>
#include <csignal>

#include "WindowScreen.h"

DockController::DockController(QObject *parent)
    : QObject(parent)
    , m_distroLogoName(detectDistroLogoName())
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        bus.registerObject(QStringLiteral("/AetherShell"), this, QDBusConnection::ExportScriptableSlots);
        bus.registerService(QStringLiteral("org.aether.Shell"));
    }
}

void DockController::toggleLauncher()
{
    // KWin calls this for the Meta key alone, which concerns no bar in particular: the screen is the
    // one of the active window, or the one under the pointer.
    toggleUtilityProcess(QStringLiteral("aether-launcher"), screenArguments(kwinActiveOutputName()));
}

void DockController::toggleControlPanel()
{
    toggleUtilityProcess(QStringLiteral("aether-control-panel"), screenArguments(kwinActiveOutputName()));
}

QWindow *DockController::targetWindow() const
{
    return m_targetWindow;
}

void DockController::setTargetWindow(QWindow *window)
{
    if (m_targetWindow == window) {
        return;
    }
    m_targetWindow = window;
    Q_EMIT targetWindowChanged();
    applyLayerShell();
}

bool DockController::fullWidth() const
{
    return m_fullWidth;
}

void DockController::setFullWidth(bool fullWidth)
{
    if (m_fullWidth == fullWidth) {
        return;
    }
    m_fullWidth = fullWidth;
    Q_EMIT fullWidthChanged();
    applyLayerShell();
}

bool DockController::centered() const
{
    return m_centered;
}

void DockController::setCentered(bool centered)
{
    if (m_centered == centered) {
        return;
    }
    m_centered = centered;
    Q_EMIT centeredChanged();
}

bool DockController::reserveSpace() const
{
    return m_reserveSpace;
}

void DockController::setReserveSpace(bool reserve)
{
    if (m_reserveSpace == reserve) {
        return;
    }
    m_reserveSpace = reserve;
    Q_EMIT reserveSpaceChanged();
    applyLayerShell();
}

int DockController::pillWidth() const
{
    return m_pillWidth;
}

void DockController::setPillWidth(int width)
{
    if (m_pillWidth == width) {
        return;
    }
    m_pillWidth = width;
    Q_EMIT pillWidthChanged();
    if (!m_fullWidth) {
        applyLayerShell();
    }
}

int DockController::barHeight() const { return m_barHeight; }
void DockController::setBarHeight(int height)
{
    const int clamped = qBound(40, height, 84);
    if (m_barHeight == clamped) return;
    m_barHeight = clamped;
    Q_EMIT barHeightChanged();
    applyLayerShell();
}

int DockController::sideMargin() const { return m_sideMargin; }
void DockController::setSideMargin(int margin)
{
    const int clamped = qBound(0, margin, 240);
    if (m_sideMargin == clamped) return;
    m_sideMargin = clamped;
    Q_EMIT sideMarginChanged();
    applyLayerShell();
}

QString DockController::position() const { return m_position; }
void DockController::setPosition(const QString &position)
{
    const QString norm = (position == QStringLiteral("top")) ? QStringLiteral("top") : QStringLiteral("bottom");
    if (m_position == norm) return;
    m_position = norm;
    Q_EMIT positionChanged();
    applyLayerShell();
}

void DockController::applyLayerShell()
{
    if (!m_targetWindow) {
        return;
    }

    auto *layerWindow = LayerShellQt::Window::get(m_targetWindow);
    if (!layerWindow) {
        return;
    }

    layerWindow->setLayer(LayerShellQt::Window::LayerTop);
    layerWindow->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    layerWindow->setScope(QStringLiteral("aether-dock"));
    if (m_targetWindow->screen()) {
        layerWindow->setScreen(m_targetWindow->screen());
    }

    const bool isTop = (m_position == QStringLiteral("top"));
    const LayerShellQt::Window::Anchor edgeAnchor = isTop
        ? LayerShellQt::Window::AnchorTop
        : LayerShellQt::Window::AnchorBottom;

    if (m_fullWidth) {
        const int edgeMargin = 6;
        const int screenWidth = m_targetWindow->screen()
            ? m_targetWindow->screen()->geometry().width()
            : 1920;
        layerWindow->setAnchors(LayerShellQt::Window::Anchors(
            edgeAnchor
            | LayerShellQt::Window::AnchorLeft
            | LayerShellQt::Window::AnchorRight));
        layerWindow->setMargins(QMargins(m_sideMargin, isTop ? edgeMargin : 0, m_sideMargin, isTop ? 0 : edgeMargin));
        layerWindow->setExclusiveEdge(edgeAnchor);
        layerWindow->setExclusiveZone(m_reserveSpace ? (m_barHeight + edgeMargin) : 0);
        m_targetWindow->setHeight(m_barHeight);
        m_targetWindow->setWidth(qMax(320, screenWidth - m_sideMargin * 2));
    } else {
        const int dockHeight = qMax(56, m_barHeight + 8);
        layerWindow->setAnchors(edgeAnchor);
        layerWindow->setMargins(QMargins(0, isTop ? 10 : 0, 0, isTop ? 0 : 10));
        layerWindow->setExclusiveEdge(edgeAnchor);
        layerWindow->setExclusiveZone(m_reserveSpace ? (dockHeight + 10) : 0);
        m_targetWindow->setHeight(dockHeight);
        m_targetWindow->setWidth(m_pillWidth);
    }
}

QString DockController::utilityProcessPattern(const QString &executablePath)
{
    // POSIX class instead of "\s": the pattern is evaluated by pgrep (ERE), not by PCRE.
    return QStringLiteral("^") + QRegularExpression::escape(executablePath) + QStringLiteral("($|[[:space:]])");
}

// The command lines of the running instances of a utility, as `pgrep -a` lists them:
// "process id executable arguments…".
static QStringList utilityCommandLines(const QString &pattern)
{
    QProcess pgrep;
    pgrep.start(QStringLiteral("pgrep"), {QStringLiteral("-a"), QStringLiteral("-f"), pattern});
    if (!pgrep.waitForFinished(300) || pgrep.exitCode() != 0) {
        return {};
    }
    const QString out = QString::fromLocal8Bit(pgrep.readAllStandardOutput());
    return out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

// Ends the processes `pgrep -a` listed: their id is the first field of each line. By id and not by
// the pattern again: the instance started right after one on another screen gives way must not be
// caught by a pkill still reading the process table. A process already gone needs nothing.
static void terminateProcesses(const QStringList &commandLines)
{
    for (const QString &line : commandLines) {
        ::kill(line.section(QLatin1Char(' '), 0, 0).toLong(), SIGTERM);
    }
}

void DockController::toggleUtilityProcess(const QString &binaryName, const QStringList &args)
{
    const QString binDir = QCoreApplication::applicationDirPath();
    const QString exePath = QDir(binDir).filePath(binaryName);
    if (!QFileInfo::exists(exePath)) {
        return;
    }

    // `pgrep -f` matches whole command lines: anchor to the exact executable path so that
    // unrelated processes that merely mention the name are never signalled.
    const QString pattern = utilityProcessPattern(exePath);
    const QStringList running = utilityCommandLines(pattern);
    if (!running.isEmpty()) {
        terminateProcesses(running);
        // The instance shown on this screen is closed. One shown on another screen gives way to
        // the instance requested here.
        if (utilityRunsOnScreen(running, screenNameFromArguments(args))) {
            return;
        }
    }

    QProcess::startDetached(exePath, args);
}

// Every bar names its own screen: the window opens on the screen the user clicked.
void DockController::openLauncher()
{
    toggleUtilityProcess(QStringLiteral("aether-launcher"), screenArguments(screenNameOf(m_targetWindow)));
}

void DockController::openControlPanel()
{
    toggleUtilityProcess(QStringLiteral("aether-control-panel"), screenArguments(screenNameOf(m_targetWindow)));
}

void DockController::openControlPanelPage(int page)
{
    toggleUtilityProcess(QStringLiteral("aether-control-panel"),
                         QStringList{QStringLiteral("--page=%1").arg(page)}
                             + screenArguments(screenNameOf(m_targetWindow)));
}

void DockController::openSnapLayouts()
{
    toggleUtilityProcess(QStringLiteral("aether-snap-layouts"), screenArguments(screenNameOf(m_targetWindow)));
}

void DockController::positionPreviewWindow(QWindow *win, int iconCenterXInDock, int previewWidth, int edgeMargin, bool dockAtTop)
{
    if (!win) {
        return;
    }
    int screenWidth = 1920;
    int dockLeftOnScreen = m_sideMargin;
    QScreen *scr = m_targetWindow ? m_targetWindow->screen() : nullptr;
    if (scr) {
        screenWidth = scr->geometry().width();
        if (!m_fullWidth && m_targetWindow) {
            dockLeftOnScreen = qMax(0, (screenWidth - m_targetWindow->width()) / 2);
        }
    }

    const int rawLeft = dockLeftOnScreen + iconCenterXInDock - (previewWidth / 2);
    const int clampedLeft = qBound(8, rawLeft, qMax(8, screenWidth - previewWidth - 8));

    if (auto *layerWin = LayerShellQt::Window::get(win)) {
        if (scr) {
            win->setScreen(scr);
            layerWin->setScreen(scr);
        }
        layerWin->setLayer(LayerShellQt::Window::LayerOverlay);
        layerWin->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layerWin->setExclusiveZone(0);
        layerWin->setScope(QStringLiteral("aether-dock-preview"));
        LayerShellQt::Window::Anchors anchors(LayerShellQt::Window::AnchorLeft);
        anchors.setFlag(dockAtTop ? LayerShellQt::Window::AnchorTop : LayerShellQt::Window::AnchorBottom);
        layerWin->setAnchors(anchors);
        layerWin->setMargins(QMargins(clampedLeft,
                                      dockAtTop ? edgeMargin : 0,
                                      0,
                                      dockAtTop ? 0 : edgeMargin));
    }
}

void DockController::nextDesktop()
{
    QDBusInterface kwin(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"));
    if (kwin.isValid()) {
        kwin.asyncCall(QStringLiteral("nextDesktop"));
    }
}

void DockController::previousDesktop()
{
    QDBusInterface kwin(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"));
    if (kwin.isValid()) {
        kwin.asyncCall(QStringLiteral("previousDesktop"));
    }
}

void DockController::toggleShowDesktop()
{
    QDBusInterface kwin(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"));
    if (kwin.isValid()) {
        const bool showing = kwin.property("showingDesktop").toBool();
        kwin.asyncCall(QStringLiteral("showDesktop"), !showing);
    }
}

QStringList DockController::runningAppIds(const QVariantList &pinnedApps) const
{
    QSet<QString> activeComms;
    QDir procDir(QStringLiteral("/proc"));
    const QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool ok = false;
        entry.toInt(&ok);
        if (!ok) continue;
        QFile commFile(QStringLiteral("/proc/") + entry + QStringLiteral("/comm"));
        if (commFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            activeComms.insert(QString::fromUtf8(commFile.readAll()).trimmed());
        }
    }

    QStringList running;
    for (const QVariant &v : pinnedApps) {
        const QVariantMap map = v.toMap();
        const QString id = map.value(QStringLiteral("id")).toString();
        const QStringList cmds = map.value(QStringLiteral("cmds")).toStringList();
        for (const QString &cmd : cmds) {
            const QString shortComm = cmd.left(15);
            if (activeComms.contains(cmd) || activeComms.contains(shortComm)) {
                running.append(id);
                break;
            }
        }
    }
    return running;
}

bool DockController::useDistroLogo() const
{
    return m_useDistroLogo;
}

void DockController::setUseDistroLogo(bool useDistro)
{
    if (m_useDistroLogo == useDistro) {
        return;
    }
    m_useDistroLogo = useDistro;
    Q_EMIT useDistroLogoChanged();
    Q_EMIT resolvedStartLogoChanged();
}

QString DockController::customLogoPath() const
{
    return m_customLogoPath;
}

void DockController::setCustomLogoPath(const QString &path)
{
    if (m_customLogoPath == path) {
        return;
    }
    m_customLogoPath = path;
    Q_EMIT customLogoPathChanged();
    Q_EMIT resolvedStartLogoChanged();
}

QString DockController::resolvedStartLogo() const
{
    if (!m_customLogoPath.isEmpty()) {
        return m_customLogoPath;
    }
    if (m_useDistroLogo && !m_distroLogoName.isEmpty()) {
        return QStringLiteral("image://theme/") + m_distroLogoName;
    }
    return QStringLiteral("qrc:/qt/qml/Aether/Dock/aether-logo.svg");
}

QString DockController::detectDistroLogoName()
{
    QFile osRelease(QStringLiteral("/etc/os-release"));
    if (!osRelease.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    QTextStream in(&osRelease);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith(QStringLiteral("LOGO="))) {
            QString val = line.mid(5).trimmed();
            if (val.startsWith(QLatin1Char('"')) && val.endsWith(QLatin1Char('"'))) {
                val = val.mid(1, val.length() - 2);
            }
            return val;
        }
    }
    return {};
}
