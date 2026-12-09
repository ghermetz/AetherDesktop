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
#include <QDateTime>
#include <QTimer>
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
    scheduleLayerShellUpdate();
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
    scheduleLayerShellUpdate();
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
        scheduleLayerShellUpdate();
    }
}

int DockController::barHeight() const { return m_barHeight; }
void DockController::setBarHeight(int height)
{
    const int clamped = qBound(40, height, 84);
    if (m_barHeight == clamped) return;
    m_barHeight = clamped;
    Q_EMIT barHeightChanged();
    scheduleLayerShellUpdate();
}

int DockController::sideMargin() const { return m_sideMargin; }
void DockController::setSideMargin(int margin)
{
    const int clamped = qBound(0, margin, 240);
    if (m_sideMargin == clamped) return;
    m_sideMargin = clamped;
    Q_EMIT sideMarginChanged();
    scheduleLayerShellUpdate();
}

QString DockController::position() const { return m_position; }
void DockController::setPosition(const QString &position)
{
    const QString norm = (position == QStringLiteral("top")) ? QStringLiteral("top") : QStringLiteral("bottom");
    if (m_position == norm) return;
    m_position = norm;
    Q_EMIT positionChanged();
    scheduleLayerShellUpdate();
}

void DockController::scheduleLayerShellUpdate()
{
    if (!m_targetWindow || !m_targetWindow->isVisible()) {
        applyLayerShell(false);
        return;
    }
    if (m_layerUpdateScheduled) {
        return;
    }
    m_layerUpdateScheduled = true;
    QTimer::singleShot(30, this, [this]() {
        m_layerUpdateScheduled = false;
        applyLayerShell(true);
    });
}

void DockController::applyLayerShell(bool allowRemap)
{
    if (!m_targetWindow) {
        return;
    }

    auto *layerWindow = LayerShellQt::Window::get(m_targetWindow);
    if (!layerWindow) {
        return;
    }

    const bool isTop = (m_position == QStringLiteral("top"));
    const LayerShellQt::Window::Anchor edgeAnchor = isTop
        ? LayerShellQt::Window::AnchorTop
        : LayerShellQt::Window::AnchorBottom;
    const int screenWidth = m_targetWindow->screen()
        ? m_targetWindow->screen()->geometry().width()
        : 1920;

    const LayerShellQt::Window::Anchors newAnchors = m_fullWidth
        ? LayerShellQt::Window::Anchors(edgeAnchor | LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight)
        : LayerShellQt::Window::Anchors(edgeAnchor);
    const int edgeMargin = 6; // pill and bar alike: the pill sat 4 px higher than the bar
    const QMargins newMargins = m_fullWidth
        ? QMargins(m_sideMargin, isTop ? edgeMargin : 0, m_sideMargin, isTop ? 0 : edgeMargin)
        : QMargins(0, isTop ? edgeMargin : 0, 0, isTop ? 0 : edgeMargin);
    const int newHeight = m_fullWidth ? m_barHeight : qMax(56, m_barHeight + 8);
    const int newWidth = m_fullWidth
        ? qMax(320, screenWidth - m_sideMargin * 2)
        : qBound(220, m_pillWidth, qMax(320, screenWidth - 24));
    // KWin reserves the zone plus the margin on that edge, so the margin must not be counted again here:
    // the zone is the bar's height and a small gap, which is all that separates a maximized window from it.
    const int newExclusiveZone = m_reserveSpace ? (newHeight + 2) : 0;

    // On KWin Wayland (zwlr_layer_shell_v1), changing anchors or switching between full-width
    // and pill sizing on an already-mapped surface requires hiding and re-showing so the
    // compositor re-creates the layer surface cleanly with the new anchors and dimensions.
    const bool needsRemap = allowRemap && m_targetWindow->isVisible()
        && (layerWindow->anchors() != newAnchors
            || layerWindow->margins() != newMargins
            || layerWindow->exclusionZone() != newExclusiveZone
            || m_targetWindow->height() != newHeight);
    // A width change alone (the pill follows its content) is a plain resize of a surface anchored to one
    // edge: no hide and show, which dropped the reserved area on KWin when they came in quick succession.

    if (needsRemap) {
        m_targetWindow->hide();
    }

    layerWindow->setLayer(LayerShellQt::Window::LayerTop);
    layerWindow->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    layerWindow->setScope(QStringLiteral("aether-dock"));
    if (m_targetWindow->screen()) {
        layerWindow->setScreen(m_targetWindow->screen());
    }
    layerWindow->setAnchors(newAnchors);
    layerWindow->setMargins(newMargins);
    layerWindow->setExclusiveEdge(edgeAnchor);
    layerWindow->setExclusiveZone(newExclusiveZone);
    m_targetWindow->setHeight(newHeight);
    m_targetWindow->setWidth(newWidth);

    if (needsRemap) {
        m_targetWindow->show();
    }
}

QString DockController::utilityProcessPattern(const QString &executablePath)
{
    // POSIX class instead of "\s": the pattern is evaluated by pgrep (ERE), not by PCRE.
    return QStringLiteral("^") + QRegularExpression::escape(executablePath) + QStringLiteral("($|[[:space:]])");
}

// The command lines of the running instances of a utility, in the form `pgrep -a` printed:
// "process id executable arguments…". Read from /proc: `pgrep -f` took 80 to 460 ms on a loaded
// session, longer than the 300 ms the dock could afford to wait on its GUI thread, and a timeout
// made a running utility look closed (the click then opened a second one instead of closing it).
static QStringList utilityCommandLines(const QString &pattern)
{
    const QRegularExpression re(pattern);
    QStringList found;
    const QStringList pids = QDir(QStringLiteral("/proc")).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    const qint64 self = QCoreApplication::applicationPid();
    for (const QString &pid : pids) {
        bool isPid = false;
        const qint64 id = pid.toLongLong(&isPid);
        if (!isPid || id == self) {
            continue;
        }
        QFile file(QStringLiteral("/proc/") + pid + QStringLiteral("/cmdline"));
        if (!file.open(QIODevice::ReadOnly)) {
            continue; // gone since the listing, or not ours to read
        }
        QByteArray raw = file.read(4096);
        raw.replace('\0', ' ');
        const QString commandLine = QString::fromLocal8Bit(raw).trimmed();
        if (!commandLine.isEmpty() && re.match(commandLine).hasMatch()) {
            found.append(pid + QLatin1Char(' ') + commandLine);
        }
    }
    return found;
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

QPoint DockController::barMenuAnchor(int localX) const
{
    if (!m_targetWindow || !m_targetWindow->screen()) {
        return {localX, 0};
    }
    const QRect screen = m_targetWindow->screen()->geometry();
    const bool isTop = (m_position == QStringLiteral("top"));
    const int edgeMargin = 6; // same margin as applyLayerShell()
    const int left = m_fullWidth ? screen.x() + m_sideMargin
                                 : screen.x() + (screen.width() - m_targetWindow->width()) / 2;
    const int y = isTop ? screen.y() + edgeMargin + m_targetWindow->height()
                        : screen.y() + screen.height() - edgeMargin - m_targetWindow->height();
    return {left + localX, y};
}

void DockController::snapshotUtility(const QString &binaryName)
{
    const QString exePath = QDir(QCoreApplication::applicationDirPath()).filePath(binaryName);
    m_pressSnapshots.insert(binaryName, {utilityCommandLines(utilityProcessPattern(exePath)),
                                         QDateTime::currentMSecsSinceEpoch()});
}

void DockController::notePointerPress()
{
    for (const QString &name : {QStringLiteral("aether-launcher"), QStringLiteral("aether-control-panel"),
                                QStringLiteral("aether-snap-layouts")}) {
        snapshotUtility(name);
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

    // The utility was open when the button was pressed but closed itself on losing focus before the
    // click ended: that click means "close", not "open it again".
    QStringList seen = running;
    const PressSnapshot snapshot = m_pressSnapshots.take(binaryName);
    if (seen.isEmpty() && QDateTime::currentMSecsSinceEpoch() - snapshot.takenAtMs < 2000) {
        seen = snapshot.commandLines;
    }

    if (!running.isEmpty()) {
        terminateProcesses(running);
    }
    // The instance shown on this screen is closed. One shown on another screen gives way to
    // the instance requested here.
    if (!seen.isEmpty() && utilityRunsOnScreen(seen, screenNameFromArguments(args))) {
        return;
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

void DockController::toggleOverview()
{
    invokeKWinShortcut(QStringLiteral("Overview"));
}

void DockController::showAllWindows()
{
    invokeKWinShortcut(QStringLiteral("ExposeAll"));
}

void DockController::invokeKWinShortcut(const QString &action)
{
    // KWin hosts the global shortcut daemon: invoking one of its actions is the documented way to
    // toggle an effect from another process, and it follows the user's own shortcut configuration.
    QDBusInterface accel(QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/component/kwin"),
                         QStringLiteral("org.kde.kglobalaccel.Component"));
    if (accel.isValid()) {
        accel.asyncCall(QStringLiteral("invokeShortcut"), action);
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
