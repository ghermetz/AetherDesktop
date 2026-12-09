#include "AetherSettings.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QStandardPaths>

AetherSettings::AetherSettings(QObject *parent)
    : QObject(parent)
    , m_pinnedApps(defaultPinnedApps())
{
    const QString configRoot = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    m_configPath = QDir(configRoot).filePath(QStringLiteral("aether/aetherrc"));
    ensureConfigExists();
    reload();

    const QString cfgDir = QFileInfo(m_configPath).absolutePath();
    if (QDir(cfgDir).exists()) {
        m_watcher.addPath(cfgDir);
    }
    if (QFileInfo::exists(m_configPath)) {
        m_watcher.addPath(m_configPath);
    }
    auto handleChange = [this]() {
        reload();
        if (QFileInfo::exists(m_configPath) && !m_watcher.files().contains(m_configPath)) {
            m_watcher.addPath(m_configPath);
        }
    };
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, handleChange);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, handleChange);
}

QVariantList AetherSettings::defaultPinnedApps()
{
    return {
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("pcmanfm-qt.desktop")},
            {QStringLiteral("label"), QStringLiteral("Fichiers (PCManFM)")},
            {QStringLiteral("icon"), QStringLiteral("pcmanfm-qt")},
            {QStringLiteral("cmds"), QStringList{QStringLiteral("aether-files"), QStringLiteral("pcmanfm-qt"), QStringLiteral("nemo"), QStringLiteral("dolphin")}}
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("firefox.desktop")},
            {QStringLiteral("label"), QStringLiteral("Navigateur (Firefox)")},
            {QStringLiteral("icon"), QStringLiteral("firefox")},
            {QStringLiteral("cmds"), QStringList{QStringLiteral("firefox")}}
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("org.kde.kwrite.desktop")},
            {QStringLiteral("label"), QStringLiteral("Éditeur (KWrite)")},
            {QStringLiteral("icon"), QStringLiteral("kwrite")},
            {QStringLiteral("cmds"), QStringList{QStringLiteral("kwrite"), QStringLiteral("kate")}}
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("org.kde.spectacle.desktop")},
            {QStringLiteral("label"), QStringLiteral("Capture d'écran (Spectacle)")},
            {QStringLiteral("icon"), QStringLiteral("spectacle")},
            {QStringLiteral("cmds"), QStringList{QStringLiteral("spectacle")}}
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("org.kde.konsole.desktop")},
            {QStringLiteral("label"), QStringLiteral("Terminal (Konsole)")},
            {QStringLiteral("icon"), QStringLiteral("utilities-terminal")},
            {QStringLiteral("cmds"), QStringList{QStringLiteral("konsole"), QStringLiteral("foot"), QStringLiteral("alacritty"), QStringLiteral("kitty")}}
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("aether-settings.desktop")},
            {QStringLiteral("label"), QStringLiteral("Paramètres Aether")},
            {QStringLiteral("icon"), QStringLiteral("preferences-system")},
            {QStringLiteral("cmds"), QStringList{QStringLiteral("aether-settings"), QStringLiteral("aether-control-panel")}}
        }
    };
}

void AetherSettings::ensureConfigExists()
{
    const QFileInfo info(m_configPath);
    QDir().mkpath(info.absolutePath());
    if (!info.exists()) {
        QSettings s(m_configPath, QSettings::IniFormat);
        s.setValue(QStringLiteral("Appearance/themeMode"), m_themeMode);
        s.setValue(QStringLiteral("Appearance/glassOpacity"), m_glassOpacity);
        s.setValue(QStringLiteral("Appearance/windowEffectEnabled"), m_windowEffectEnabled);
        s.setValue(QStringLiteral("Appearance/reducedMotion"), m_reducedMotion);
        s.setValue(QStringLiteral("Appearance/wallpaperPath"), m_wallpaperPath);
        s.setValue(QStringLiteral("Dock/fullWidth"), m_dockFullWidth);
        s.setValue(QStringLiteral("Dock/centered"), m_dockCentered);
        s.setValue(QStringLiteral("Dock/useDistroLogo"), m_useDistroLogo);
        s.setValue(QStringLiteral("Dock/height"), m_dockHeight);
        s.setValue(QStringLiteral("Dock/sideMargin"), m_dockSideMargin);
        s.setValue(QStringLiteral("Dock/cornerRadius"), m_dockCornerRadius);
        s.setValue(QStringLiteral("Dock/position"), m_dockPosition);
        s.sync();
    }
}

void AetherSettings::reload()
{
    QSettings s(m_configPath, QSettings::IniFormat);

    // Values are bounded on read as on write: aetherrc is a plain text file that anyone can edit by hand.
    // 2 is the last Theme.Mode (HighContrast).
    const int newTheme = qBound(0, s.value(QStringLiteral("Appearance/themeMode"), 0).toInt(), 2);
    if (m_themeMode != newTheme) { m_themeMode = newTheme; Q_EMIT themeModeChanged(); }

    const double newOpacity = qBound(0.10, s.value(QStringLiteral("Appearance/glassOpacity"), 0.26).toDouble(), 1.0);
    if (!qFuzzyCompare(m_glassOpacity, newOpacity)) { m_glassOpacity = newOpacity; Q_EMIT glassOpacityChanged(); }

    const bool newEffect = s.value(QStringLiteral("Appearance/windowEffectEnabled"), true).toBool();
    if (m_windowEffectEnabled != newEffect) { m_windowEffectEnabled = newEffect; Q_EMIT windowEffectEnabledChanged(); }

    const bool newReduced = s.value(QStringLiteral("Appearance/reducedMotion"), false).toBool();
    if (m_reducedMotion != newReduced) { m_reducedMotion = newReduced; Q_EMIT reducedMotionChanged(); }

    const QString newWallpaper = s.value(QStringLiteral("Appearance/wallpaperPath"), QString()).toString();
    if (m_wallpaperPath != newWallpaper) { m_wallpaperPath = newWallpaper; Q_EMIT wallpaperPathChanged(); }

    const bool newFullWidth = s.value(QStringLiteral("Dock/fullWidth"), true).toBool();
    if (m_dockFullWidth != newFullWidth) { m_dockFullWidth = newFullWidth; Q_EMIT dockFullWidthChanged(); }

    const bool newCentered = s.value(QStringLiteral("Dock/centered"), false).toBool();
    if (m_dockCentered != newCentered) { m_dockCentered = newCentered; Q_EMIT dockCenteredChanged(); }

    const bool newDistroLogo = s.value(QStringLiteral("Dock/useDistroLogo"), false).toBool();
    if (m_useDistroLogo != newDistroLogo) { m_useDistroLogo = newDistroLogo; Q_EMIT useDistroLogoChanged(); }

    const int newHeight = qBound(40, s.value(QStringLiteral("Dock/height"), 56).toInt(), 84);
    if (m_dockHeight != newHeight) { m_dockHeight = newHeight; Q_EMIT dockHeightChanged(); }

    const int newMargin = qBound(0, s.value(QStringLiteral("Dock/sideMargin"), 8).toInt(), 240);
    if (m_dockSideMargin != newMargin) { m_dockSideMargin = newMargin; Q_EMIT dockSideMarginChanged(); }

    const int newRadius = qBound(0, s.value(QStringLiteral("Dock/cornerRadius"), 16).toInt(), 32);
    if (m_dockCornerRadius != newRadius) { m_dockCornerRadius = newRadius; Q_EMIT dockCornerRadiusChanged(); }

    const QString rawPos = s.value(QStringLiteral("Dock/position"), QStringLiteral("bottom")).toString();
    const QString newPos = (rawPos == QStringLiteral("top")) ? QStringLiteral("top") : QStringLiteral("bottom");
    if (m_dockPosition != newPos) { m_dockPosition = newPos; Q_EMIT dockPositionChanged(); }

    const QString pinnedJson = s.value(QStringLiteral("Dock/pinnedAppsJson"), QString()).toString();
    if (!pinnedJson.isEmpty()) {
        const QJsonDocument doc = QJsonDocument::fromJson(pinnedJson.toUtf8());
        if (doc.isArray()) {
            const QVariantList loaded = doc.array().toVariantList();
            if (m_pinnedApps != loaded) {
                m_pinnedApps = loaded;
                Q_EMIT pinnedAppsChanged();
            }
        }
    }
}

void AetherSettings::saveValue(const QString &key, const QVariant &value)
{
    ensureConfigExists();
    QSettings s(m_configPath, QSettings::IniFormat);
    s.setValue(key, value);
    s.sync();
}

QString AetherSettings::configFilePath() const { return m_configPath; }

int AetherSettings::themeMode() const { return m_themeMode; }
void AetherSettings::setThemeMode(int mode)
{
    if (m_themeMode == mode) return;
    m_themeMode = mode;
    saveValue(QStringLiteral("Appearance/themeMode"), mode);
    Q_EMIT themeModeChanged();
}

double AetherSettings::glassOpacity() const { return m_glassOpacity; }
void AetherSettings::setGlassOpacity(double opacity)
{
    const double clamped = qBound(0.10, opacity, 1.0);
    if (qFuzzyCompare(m_glassOpacity, clamped)) return;
    m_glassOpacity = clamped;
    saveValue(QStringLiteral("Appearance/glassOpacity"), clamped);
    Q_EMIT glassOpacityChanged();
}

bool AetherSettings::windowEffectEnabled() const { return m_windowEffectEnabled; }
void AetherSettings::setWindowEffectEnabled(bool enabled)
{
    if (m_windowEffectEnabled == enabled) return;
    m_windowEffectEnabled = enabled;
    saveValue(QStringLiteral("Appearance/windowEffectEnabled"), enabled);
    Q_EMIT windowEffectEnabledChanged();
}

bool AetherSettings::reducedMotion() const { return m_reducedMotion; }
void AetherSettings::setReducedMotion(bool reduced)
{
    if (m_reducedMotion == reduced) return;
    m_reducedMotion = reduced;
    saveValue(QStringLiteral("Appearance/reducedMotion"), reduced);
    Q_EMIT reducedMotionChanged();
}

bool AetherSettings::dockFullWidth() const { return m_dockFullWidth; }
void AetherSettings::setDockFullWidth(bool fullWidth)
{
    if (m_dockFullWidth == fullWidth) return;
    m_dockFullWidth = fullWidth;
    saveValue(QStringLiteral("Dock/fullWidth"), fullWidth);
    Q_EMIT dockFullWidthChanged();
}

bool AetherSettings::dockCentered() const { return m_dockCentered; }
void AetherSettings::setDockCentered(bool centered)
{
    if (m_dockCentered == centered) return;
    m_dockCentered = centered;
    saveValue(QStringLiteral("Dock/centered"), centered);
    Q_EMIT dockCenteredChanged();
}

bool AetherSettings::useDistroLogo() const { return m_useDistroLogo; }
void AetherSettings::setUseDistroLogo(bool useDistro)
{
    if (m_useDistroLogo == useDistro) return;
    m_useDistroLogo = useDistro;
    saveValue(QStringLiteral("Dock/useDistroLogo"), useDistro);
    Q_EMIT useDistroLogoChanged();
}

QString AetherSettings::wallpaperPath() const { return m_wallpaperPath; }
void AetherSettings::setWallpaperPath(const QString &path)
{
    if (m_wallpaperPath == path) return;
    m_wallpaperPath = path;
    saveValue(QStringLiteral("Appearance/wallpaperPath"), path);
    Q_EMIT wallpaperPathChanged();
}

int AetherSettings::dockHeight() const { return m_dockHeight; }
void AetherSettings::setDockHeight(int height)
{
    const int clamped = qBound(40, height, 84);
    if (m_dockHeight == clamped) return;
    m_dockHeight = clamped;
    saveValue(QStringLiteral("Dock/height"), clamped);
    Q_EMIT dockHeightChanged();
}

int AetherSettings::dockSideMargin() const { return m_dockSideMargin; }
void AetherSettings::setDockSideMargin(int margin)
{
    const int clamped = qBound(0, margin, 240);
    if (m_dockSideMargin == clamped) return;
    m_dockSideMargin = clamped;
    saveValue(QStringLiteral("Dock/sideMargin"), clamped);
    Q_EMIT dockSideMarginChanged();
}

int AetherSettings::dockCornerRadius() const { return m_dockCornerRadius; }
void AetherSettings::setDockCornerRadius(int radius)
{
    const int clamped = qBound(0, radius, 32);
    if (m_dockCornerRadius == clamped) return;
    m_dockCornerRadius = clamped;
    saveValue(QStringLiteral("Dock/cornerRadius"), clamped);
    Q_EMIT dockCornerRadiusChanged();
}

QString AetherSettings::dockPosition() const { return m_dockPosition; }
void AetherSettings::setDockPosition(const QString &position)
{
    const QString norm = (position == QStringLiteral("top")) ? QStringLiteral("top") : QStringLiteral("bottom");
    if (m_dockPosition == norm) return;
    m_dockPosition = norm;
    saveValue(QStringLiteral("Dock/position"), norm);
    Q_EMIT dockPositionChanged();
}

QVariantList AetherSettings::pinnedApps() const { return m_pinnedApps; }
void AetherSettings::setPinnedApps(const QVariantList &apps)
{
    m_pinnedApps = apps;
    const QJsonDocument doc(QJsonArray::fromVariantList(apps));
    saveValue(QStringLiteral("Dock/pinnedAppsJson"), QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
    Q_EMIT pinnedAppsChanged();
}

bool AetherSettings::isPinned(const QString &appId) const
{
    for (const QVariant &v : m_pinnedApps) {
        if (v.toMap().value(QStringLiteral("id")).toString() == appId) {
            return true;
        }
    }
    return false;
}

void AetherSettings::pinApp(const QString &appId, const QString &label, const QString &icon, const QStringList &cmds)
{
    if (appId.isEmpty() || isPinned(appId)) {
        return;
    }
    QVariantList updated = m_pinnedApps;
    updated.append(QVariantMap{
        {QStringLiteral("id"), appId},
        {QStringLiteral("label"), label},
        {QStringLiteral("icon"), icon},
        {QStringLiteral("cmds"), cmds}
    });
    setPinnedApps(updated);
}

void AetherSettings::unpinApp(const QString &appId)
{
    QVariantList updated;
    for (const QVariant &v : m_pinnedApps) {
        if (v.toMap().value(QStringLiteral("id")).toString() != appId) {
            updated.append(v);
        }
    }
    if (updated.size() != m_pinnedApps.size()) {
        setPinnedApps(updated);
    }
}

void AetherSettings::movePinnedApp(int fromIndex, int toIndex)
{
    if (fromIndex < 0 || fromIndex >= m_pinnedApps.size()
        || toIndex < 0 || toIndex >= m_pinnedApps.size()
        || fromIndex == toIndex) {
        return;
    }
    QVariantList updated = m_pinnedApps;
    updated.move(fromIndex, toIndex);
    setPinnedApps(updated);
}

void AetherSettings::resetPinnedApps()
{
    setPinnedApps(defaultPinnedApps());
}
