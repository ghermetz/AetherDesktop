import QtQuick
import QtTest
import Aether.DesignSystem
import Aether.Components

TestCase {
    id: tc
    name: "DesignSystemTests"

    Component {
        id: buttonComp
        AetherButton { text: "Test" }
    }

    Component {
        id: switchComp
        AetherSwitch { text: "Toggle" }
    }

    Component {
        id: cardComp
        AetherCard {}
    }

    Component {
        id: glassComp
        AetherGlassSurface {}
    }

    function test_theme_modes() {
        Theme.mode = Theme.Mode.Dark
        verify(Theme.isDark)
        verify(!Theme.isHighContrast)
        compare(Theme.colors.bgCanvas, Qt.color("#0F1117"))

        Theme.mode = Theme.Mode.Light
        verify(!Theme.isDark)
        compare(Theme.colors.bgCanvas, Qt.color("#F4F6FA"))

        Theme.mode = Theme.Mode.HighContrast
        verify(Theme.isDark)
        verify(Theme.isHighContrast)
        compare(Theme.colors.bgCanvas, Qt.color("#000000"))

        Theme.mode = Theme.Mode.Dark
    }

    function test_glass_settings_sync() {
        Theme.glassOpacity = 0.42
        Theme.windowEffectEnabled = false
        AetherSettings.reload()
        verify(Math.abs(AetherSettings.glassOpacity - 0.42) < 0.01)
        verify(!AetherSettings.windowEffectEnabled)

        Theme.glassOpacity = 0.26
        Theme.windowEffectEnabled = true
    }

    function test_reduced_motion() {
        Theme.reducedMotion = false
        compare(Theme.motion.fast, 120)
        Theme.reducedMotion = true
        compare(Theme.motion.fast, 0)
        compare(Theme.motion.normal, 0)
        compare(Theme.motion.slow, 0)
        Theme.reducedMotion = false
    }

    function test_components_instantiate() {
        var btn = createTemporaryObject(buttonComp, tc)
        verify(btn !== null)
        compare(btn.implicitHeight, 34)

        var sw = createTemporaryObject(switchComp, tc)
        verify(sw !== null)
        verify(!sw.checked)

        var card = createTemporaryObject(cardComp, tc)
        verify(card !== null)

        var glass = createTemporaryObject(glassComp, tc)
        verify(glass !== null)
    }

    function test_app_launcher_resolves_system_apps() {
        var konsolePath = AppLauncher.resolveExecutable(["konsole"])
        verify(konsolePath.length > 0)
        var dolphinPath = AppLauncher.resolveExecutable(["dolphin"])
        verify(dolphinPath.length > 0)
        var missingPath = AppLauncher.resolveExecutable(["nonexistent-aether-bin-xyz"])
        compare(missingPath, "")
    }
}
