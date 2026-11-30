import QtQuick

QtObject {
    required property int mode
    required property bool isHighContrast
    required property real glassOpacity

    readonly property color bgCanvas: {
        switch (mode) {
        case Theme.Mode.Light: return "#F4F6FA"
        case Theme.Mode.HighContrast: return "#000000"
        default: return "#0F1117"
        }
    }
    readonly property color bgSurface: {
        switch (mode) {
        case Theme.Mode.Light: return Qt.rgba(1.0, 1.0, 1.0, 0.72)
        case Theme.Mode.HighContrast: return "#0A0A0A"
        default: return Qt.rgba(24 / 255, 28 / 255, 36 / 255, 0.52)
        }
    }
    readonly property color bgElevated: {
        switch (mode) {
        case Theme.Mode.Light: return Qt.rgba(249 / 255, 250 / 255, 252 / 255, 0.82)
        case Theme.Mode.HighContrast: return "#141414"
        default: return Qt.rgba(34 / 255, 40 / 255, 52 / 255, 0.62)
        }
    }
    readonly property color bgHover: {
        switch (mode) {
        case Theme.Mode.Light: return Qt.rgba(0, 0, 0, 0.06)
        case Theme.Mode.HighContrast: return Qt.rgba(1, 1, 1, 0.16)
        default: return Qt.rgba(1, 1, 1, 0.08)
        }
    }
    readonly property color bgPressed: {
        switch (mode) {
        case Theme.Mode.Light: return Qt.rgba(0, 0, 0, 0.12)
        case Theme.Mode.HighContrast: return Qt.rgba(1, 1, 1, 0.25)
        default: return Qt.rgba(1, 1, 1, 0.14)
        }
    }
    readonly property color borderSubtle: {
        switch (mode) {
        case Theme.Mode.Light: return Qt.rgba(0, 0, 0, 0.10)
        case Theme.Mode.HighContrast: return Qt.rgba(1, 1, 1, 0.65)
        default: return Qt.rgba(1, 1, 1, 0.09)
        }
    }
    readonly property color textPrimary: {
        switch (mode) {
        case Theme.Mode.Light: return "#141820"
        case Theme.Mode.HighContrast: return "#FFFFFF"
        default: return "#F2F4F8"
        }
    }
    readonly property color textSecondary: {
        switch (mode) {
        case Theme.Mode.Light: return "#525C6B"
        case Theme.Mode.HighContrast: return "#E0E0E0"
        default: return "#A0AAB8"
        }
    }
    // White text must stay readable on the accent and on the danger color (WCAG AA: 4.5:1 at 13 px).
    // Dark theme: #2563EB gives 5.2:1 and #1D4ED8 6.7:1, where #3B82F6 and #60A5FA gave 3.7:1 and 2.5:1.
    // High contrast keeps its bright accents and puts dark text on them instead.
    readonly property color textOnAccent: isHighContrast ? "#0A0A0A" : "#FFFFFF"
    readonly property color accentPrimary: {
        switch (mode) {
        case Theme.Mode.Light: return "#2563EB"
        case Theme.Mode.HighContrast: return "#60A5FA"
        default: return "#2563EB"
        }
    }
    readonly property color accentHover: {
        switch (mode) {
        case Theme.Mode.Light: return "#1D4ED8"
        case Theme.Mode.HighContrast: return "#93C5FD"
        default: return "#1D4ED8"
        }
    }
    readonly property color statusSuccess: mode === Theme.Mode.Light ? "#16A34A" : (isHighContrast ? "#4ADE80" : "#22C55E")
    readonly property color statusWarning: mode === Theme.Mode.Light ? "#D97706" : (isHighContrast ? "#FBBF24" : "#F59E0B")
    readonly property color statusDanger: mode === Theme.Mode.Light ? "#DC2626" : (isHighContrast ? "#F87171" : "#DC2626")

    // --- Deepin / Liquid Glass Tokens ---
    readonly property color glassTint: {
        switch (mode) {
        case Theme.Mode.Light: return Qt.rgba(246 / 255, 248 / 255, 252 / 255, Math.min(1.0, glassOpacity + 0.18))
        case Theme.Mode.HighContrast: return "#0A0A0A"
        default: return Qt.rgba(14 / 255, 18 / 255, 26 / 255, glassOpacity)
        }
    }
    readonly property color glassBorder: {
        switch (mode) {
        case Theme.Mode.Light: return Qt.rgba(1, 1, 1, 0.72)
        case Theme.Mode.HighContrast: return Qt.rgba(1, 1, 1, 0.75)
        default: return Qt.rgba(1, 1, 1, 0.28)
        }
    }
    readonly property color glassHighlight: {
        switch (mode) {
        case Theme.Mode.Light: return Qt.rgba(1, 1, 1, 0.65)
        case Theme.Mode.HighContrast: return "transparent"
        default: return Qt.rgba(1, 1, 1, 0.22)
        }
    }
}
