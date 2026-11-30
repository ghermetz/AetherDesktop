pragma Singleton
import QtQuick

QtObject {
    id: root

    enum Mode {
        Dark,
        Light,
        HighContrast
    }

    property int mode: AetherSettings.themeMode
    property bool reducedMotion: AetherSettings.reducedMotion
    property real glassOpacity: AetherSettings.glassOpacity
    property bool windowEffectEnabled: AetherSettings.windowEffectEnabled

    onModeChanged: AetherSettings.themeMode = mode
    onReducedMotionChanged: AetherSettings.reducedMotion = reducedMotion
    onGlassOpacityChanged: AetherSettings.glassOpacity = glassOpacity
    onWindowEffectEnabledChanged: AetherSettings.windowEffectEnabled = windowEffectEnabled

    property Connections _settingsSync: Connections {
        target: AetherSettings
        function onThemeModeChanged() { root.mode = AetherSettings.themeMode }
        function onReducedMotionChanged() { root.reducedMotion = AetherSettings.reducedMotion }
        function onGlassOpacityChanged() { root.glassOpacity = AetherSettings.glassOpacity }
        function onWindowEffectEnabledChanged() { root.windowEffectEnabled = AetherSettings.windowEffectEnabled }
    }

    readonly property bool isDark: mode === Theme.Mode.Dark || mode === Theme.Mode.HighContrast
    readonly property bool isHighContrast: mode === Theme.Mode.HighContrast

    readonly property ThemeColors colors: ThemeColors {
        mode: root.mode
        isHighContrast: root.isHighContrast
        glassOpacity: root.glassOpacity
    }

    readonly property ThemeTypography typography: ThemeTypography {}
    readonly property ThemeSpacing spacing: ThemeSpacing {}
    readonly property ThemeRadius radius: ThemeRadius {}
    readonly property ThemeMotion motion: ThemeMotion {
        reducedMotion: root.reducedMotion
    }
}
