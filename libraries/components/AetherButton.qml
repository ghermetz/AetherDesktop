pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Aether.DesignSystem

T.Button {
    id: control

    enum Variant {
        Primary,
        Secondary,
        Ghost,
        Danger
    }

    property int variant: AetherButton.Variant.Secondary

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: 34

    leftPadding: Theme.spacing.lg
    rightPadding: Theme.spacing.lg
    topPadding: Theme.spacing.xs
    bottomPadding: Theme.spacing.xs

    font.family: Theme.typography.familyUi
    font.pixelSize: Theme.typography.bodySize
    font.weight: Font.Medium

    Accessible.role: Accessible.Button
    Accessible.name: control.text

    readonly property color resolvedBg: {
        if (!control.enabled) {
            return Theme.colors.bgHover
        }
        switch (control.variant) {
        case AetherButton.Variant.Primary:
            if (control.down) return Theme.colors.accentPrimary
            if (control.hovered) return Theme.colors.accentHover
            return Theme.colors.accentPrimary
        case AetherButton.Variant.Danger:
            if (control.down) return Qt.darker(Theme.colors.statusDanger, 1.15)
            if (control.hovered) return Qt.lighter(Theme.colors.statusDanger, 1.1)
            return Theme.colors.statusDanger
        case AetherButton.Variant.Ghost:
            if (control.down) return Theme.colors.bgPressed
            if (control.hovered) return Theme.colors.bgHover
            return "transparent"
        default: // Secondary
            if (control.down) return Theme.colors.bgPressed
            if (control.hovered) return Theme.colors.bgHover
            return Theme.colors.bgElevated
        }
    }

    readonly property color resolvedTextColor: {
        if (!control.enabled) return Theme.colors.textSecondary
        if (control.variant === AetherButton.Variant.Primary || control.variant === AetherButton.Variant.Danger) {
            return Theme.colors.textOnAccent
        }
        return Theme.colors.textPrimary
    }

    background: Rectangle {
        radius: Theme.radius.sm
        color: control.resolvedBg
        border.width: control.activeFocus ? 2 : (control.variant === AetherButton.Variant.Secondary ? 1 : 0)
        border.color: control.activeFocus ? Theme.colors.accentPrimary : Theme.colors.borderSubtle

        Behavior on color {
            ColorAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
        }
    }

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.resolvedTextColor
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
