#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

/**
 * @brief Persistent, cross-process live settings for Aether Desktop.
 *
 * Stored in $XDG_CONFIG_HOME/aether/aetherrc (respects QStandardPaths test mode).
 */
class Q_DECL_EXPORT AetherSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int themeMode READ themeMode WRITE setThemeMode NOTIFY themeModeChanged)
    Q_PROPERTY(double glassOpacity READ glassOpacity WRITE setGlassOpacity NOTIFY glassOpacityChanged)
    Q_PROPERTY(bool windowEffectEnabled READ windowEffectEnabled WRITE setWindowEffectEnabled NOTIFY windowEffectEnabledChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion WRITE setReducedMotion NOTIFY reducedMotionChanged)
    Q_PROPERTY(bool dockFullWidth READ dockFullWidth WRITE setDockFullWidth NOTIFY dockFullWidthChanged)
    Q_PROPERTY(bool dockCentered READ dockCentered WRITE setDockCentered NOTIFY dockCenteredChanged)
    Q_PROPERTY(bool useDistroLogo READ useDistroLogo WRITE setUseDistroLogo NOTIFY useDistroLogoChanged)
    Q_PROPERTY(QString wallpaperPath READ wallpaperPath WRITE setWallpaperPath NOTIFY wallpaperPathChanged)

    // Advanced KDE-style Dock / Taskbar customization
    Q_PROPERTY(int dockHeight READ dockHeight WRITE setDockHeight NOTIFY dockHeightChanged)
    Q_PROPERTY(int dockSideMargin READ dockSideMargin WRITE setDockSideMargin NOTIFY dockSideMarginChanged)
    Q_PROPERTY(int dockCornerRadius READ dockCornerRadius WRITE setDockCornerRadius NOTIFY dockCornerRadiusChanged)
    Q_PROPERTY(QString dockPosition READ dockPosition WRITE setDockPosition NOTIFY dockPositionChanged)
    Q_PROPERTY(QVariantList pinnedApps READ pinnedApps WRITE setPinnedApps NOTIFY pinnedAppsChanged)

public:
    explicit AetherSettings(QObject *parent = nullptr);

    int themeMode() const;
    void setThemeMode(int mode);

    double glassOpacity() const;
    void setGlassOpacity(double opacity);

    bool windowEffectEnabled() const;
    void setWindowEffectEnabled(bool enabled);

    bool reducedMotion() const;
    void setReducedMotion(bool reduced);

    bool dockFullWidth() const;
    void setDockFullWidth(bool fullWidth);

    bool dockCentered() const;
    void setDockCentered(bool centered);

    bool useDistroLogo() const;
    void setUseDistroLogo(bool useDistro);

    QString wallpaperPath() const;
    void setWallpaperPath(const QString &path);

    int dockHeight() const;
    void setDockHeight(int height);

    int dockSideMargin() const;
    void setDockSideMargin(int margin);

    int dockCornerRadius() const;
    void setDockCornerRadius(int radius);

    QString dockPosition() const;
    void setDockPosition(const QString &position);

    QVariantList pinnedApps() const;
    void setPinnedApps(const QVariantList &apps);

    Q_INVOKABLE bool isPinned(const QString &appId) const;
    Q_INVOKABLE void pinApp(const QString &appId, const QString &label, const QString &icon, const QStringList &cmds);
    Q_INVOKABLE void unpinApp(const QString &appId);
    Q_INVOKABLE void movePinnedApp(int fromIndex, int toIndex);
    Q_INVOKABLE void resetPinnedApps();

    Q_INVOKABLE void reload();
    Q_INVOKABLE QString configFilePath() const;

Q_SIGNALS:
    void themeModeChanged();
    void glassOpacityChanged();
    void windowEffectEnabledChanged();
    void reducedMotionChanged();
    void dockFullWidthChanged();
    void dockCenteredChanged();
    void useDistroLogoChanged();
    void wallpaperPathChanged();
    void dockHeightChanged();
    void dockSideMarginChanged();
    void dockCornerRadiusChanged();
    void dockPositionChanged();
    void pinnedAppsChanged();

private:
    void saveValue(const QString &key, const QVariant &value);
    void ensureConfigExists();
    static QVariantList defaultPinnedApps();

    QString m_configPath;
    QFileSystemWatcher m_watcher;

    int m_themeMode = 0;
    double m_glassOpacity = 0.26;
    bool m_windowEffectEnabled = true;
    bool m_reducedMotion = false;
    bool m_dockFullWidth = true;
    bool m_dockCentered = false;
    bool m_useDistroLogo = false;
    QString m_wallpaperPath;

    int m_dockHeight = 56;
    int m_dockSideMargin = 8;
    int m_dockCornerRadius = 16;
    QString m_dockPosition = QStringLiteral("bottom");
    QVariantList m_pinnedApps;
};
