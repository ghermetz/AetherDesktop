#pragma once

#include <QHash>
#include <QObject>
#include <QPoint>
#include <QStringList>
#include <QQmlEngine>
#include <QWindow>

/**
 * @brief Controls LayerShellQt placement for aether-dock (FullTaskbar vs FloatingPill).
 */
class DockController : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.aether.Shell")
    QML_ELEMENT
    Q_PROPERTY(QWindow *targetWindow READ targetWindow WRITE setTargetWindow NOTIFY targetWindowChanged)
    Q_PROPERTY(bool fullWidth READ fullWidth WRITE setFullWidth NOTIFY fullWidthChanged)
    Q_PROPERTY(bool centered READ centered WRITE setCentered NOTIFY centeredChanged)
    Q_PROPERTY(bool reserveSpace READ reserveSpace WRITE setReserveSpace NOTIFY reserveSpaceChanged)
    Q_PROPERTY(int pillWidth READ pillWidth WRITE setPillWidth NOTIFY pillWidthChanged)
    Q_PROPERTY(int barHeight READ barHeight WRITE setBarHeight NOTIFY barHeightChanged)
    Q_PROPERTY(int sideMargin READ sideMargin WRITE setSideMargin NOTIFY sideMarginChanged)
    Q_PROPERTY(QString position READ position WRITE setPosition NOTIFY positionChanged)
    Q_PROPERTY(bool useDistroLogo READ useDistroLogo WRITE setUseDistroLogo NOTIFY useDistroLogoChanged)
    Q_PROPERTY(QString customLogoPath READ customLogoPath WRITE setCustomLogoPath NOTIFY customLogoPathChanged)
    Q_PROPERTY(QString resolvedStartLogo READ resolvedStartLogo NOTIFY resolvedStartLogoChanged)

public:
    explicit DockController(QObject *parent = nullptr);

    QWindow *targetWindow() const;
    void setTargetWindow(QWindow *window);

    bool fullWidth() const;
    void setFullWidth(bool fullWidth);

    bool centered() const;
    void setCentered(bool centered);

    bool reserveSpace() const;
    void setReserveSpace(bool reserve);

    int pillWidth() const;
    void setPillWidth(int width);

    int barHeight() const;
    void setBarHeight(int height);

    int sideMargin() const;
    void setSideMargin(int margin);

    QString position() const;
    void setPosition(const QString &position);

    bool useDistroLogo() const;
    void setUseDistroLogo(bool useDistro);

    QString customLogoPath() const;
    void setCustomLogoPath(const QString &path);

    QString resolvedStartLogo() const;

    /// Call on the press of a button that toggles a utility window (launcher, panel, layouts): the
    /// utility closes itself when it loses focus, which the press itself causes, before the click ends.
    /// Screen coordinates of the point of the bar where a tray icon's menu must attach: the icon's
    /// horizontal centre (`localX`, in the bar's own coordinates) and the bar's edge facing the
    /// screen's centre. The bar is a layer-shell surface, so its own coordinates are not screen ones.
    Q_INVOKABLE QPoint barMenuAnchor(int localX) const;
    Q_INVOKABLE void notePointerPress();

    /// Opens the utility next to the dock executable, or closes it when it is shown (see
    /// notePointerPress()). Public so that the toggle can be tested with a stand-in executable.
    void toggleUtilityProcess(const QString &binaryName, const QStringList &args = {});
    /// Records the running instances of one utility, as notePointerPress() does for the three it knows.
    void snapshotUtility(const QString &binaryName);
    Q_INVOKABLE void openLauncher();
    Q_INVOKABLE void openControlPanel();
    Q_INVOKABLE void openControlPanelPage(int page);
    Q_INVOKABLE void openSnapLayouts();
    Q_INVOKABLE void nextDesktop();
    Q_INVOKABLE void previousDesktop();
    Q_INVOKABLE void toggleShowDesktop();
    /// Opens KWin's Overview effect (every window of the current desktop, plus the desktop grid).
    Q_INVOKABLE void toggleOverview();
    /// Opens KWin's window view with the windows of every virtual desktop.
    Q_INVOKABLE void showAllWindows();
    Q_INVOKABLE QStringList runningAppIds(const QVariantList &pinnedApps) const;
    static QString utilityProcessPattern(const QString &executablePath);
    Q_INVOKABLE void positionPreviewWindow(QWindow *win, int iconCenterXInDock, int previewWidth, int edgeMargin, bool dockAtTop);

public Q_SLOTS:
    Q_SCRIPTABLE void toggleLauncher();
    Q_SCRIPTABLE void toggleControlPanel();

Q_SIGNALS:
    void targetWindowChanged();
    void fullWidthChanged();
    void centeredChanged();
    void reserveSpaceChanged();
    void pillWidthChanged();
    void barHeightChanged();
    void sideMarginChanged();
    void positionChanged();
    void useDistroLogoChanged();
    void customLogoPathChanged();
    void resolvedStartLogoChanged();

private:
    void applyLayerShell(bool allowRemap = true);
    void scheduleLayerShellUpdate();
    static void invokeKWinShortcut(const QString &action);
    static QString detectDistroLogoName();

    QWindow *m_targetWindow = nullptr;
    bool m_fullWidth = true;
    bool m_centered = false;
    bool m_reserveSpace = false;
    int m_pillWidth = 480;
    int m_barHeight = 56;
    int m_sideMargin = 8;
    QString m_position = QStringLiteral("bottom");
    bool m_useDistroLogo = false;
    QString m_customLogoPath;
    QString m_distroLogoName;
    bool m_layerUpdateScheduled = false;
    struct PressSnapshot { QStringList commandLines; qint64 takenAtMs = 0; };
    QHash<QString, PressSnapshot> m_pressSnapshots; // executable name -> instances running at the press
};
