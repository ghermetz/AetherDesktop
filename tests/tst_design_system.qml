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

    Component {
        id: iconComp
        AetherIcon {}
    }

    Component {
        id: confirmComp
        AetherConfirmDialog {}
    }

    function luminance(c) {
        const ch = [c.r, c.g, c.b].map(function(v) { return v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4) })
        return 0.2126 * ch[0] + 0.7152 * ch[1] + 0.0722 * ch[2]
    }

    function contrast(a, b) {
        const la = luminance(a)
        const lb = luminance(b)
        return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05)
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

    function test_text_stays_readable_on_accent_and_danger() {
        // WCAG AA for 13 px text: 4.5:1. Regression guard for the dark accent (#3B82F6 gave 3.7:1).
        const modes = [Theme.Mode.Dark, Theme.Mode.Light, Theme.Mode.HighContrast]
        for (let i = 0; i < modes.length; i++) {
            Theme.mode = modes[i]
            verify(contrast(Theme.colors.textOnAccent, Theme.colors.accentPrimary) >= 4.5, "accent, mode " + modes[i])
            verify(contrast(Theme.colors.textOnAccent, Theme.colors.accentHover) >= 4.5, "accent hover, mode " + modes[i])
            verify(contrast(Theme.colors.textOnAccent, Theme.colors.statusDanger) >= 4.5, "danger, mode " + modes[i])
        }
        Theme.mode = Theme.Mode.Dark
    }

    function test_confirm_dialog_opens_and_runs_the_action_only_when_confirmed() {
        tc.width = 640
        tc.height = 400
        let runs = 0
        const dlg = createTemporaryObject(confirmComp, tc)
        verify(dlg !== null)
        dlg.confirm("Éteindre ?", "Les applications ouvertes seront fermées.", function() { runs++ })
        tryCompare(dlg, "visible", true)
        compare(dlg.title, "Éteindre ?")
        compare(dlg.message, "Les applications ouvertes seront fermées.")
        compare(runs, 0)
        const buttons = dlg.footer.children[0].children
        buttons[buttons.length - 1].clicked()
        tryCompare(dlg, "visible", false)
        compare(runs, 1)
        dlg.confirm("Autre ?", "corps", function() { runs++ })
        tryCompare(dlg, "visible", true)
        dlg.close()
        tryCompare(dlg, "visible", false)
        compare(runs, 1)
    }

    function test_app_launcher_resolves_executables() {
        // `sh` exists on every Linux system; the desktop applications the shell prefers are not installed everywhere.
        var shellPath = AppLauncher.resolveExecutable(["nonexistent-aether-bin-xyz", "sh"])
        verify(shellPath.length > 0)
        verify(shellPath.endsWith("/sh"))
        compare(AppLauncher.resolveExecutable(["nonexistent-aether-bin-xyz"]), "")
    }
}
