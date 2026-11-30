pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Aether.DesignSystem

T.Switch {
    id: control

    implicitWidth: Math.max(implicitIndicatorWidth + leftPadding + rightPadding,
                            implicitContentWidth + implicitIndicatorWidth + spacing + leftPadding + rightPadding)
    implicitHeight: Math.max(24, implicitContentHeight)
    spacing: Theme.spacing.sm

    Accessible.role: Accessible.CheckBox
    Accessible.name: control.text
    Accessible.checked: control.checked

    indicator: Rectangle {
        implicitWidth: 42
        implicitHeight: 22
        x: control.leftPadding
        y: parent.height / 2 - height / 2
        radius: Theme.radius.pill
        color: control.checked ? Theme.colors.accentPrimary : Theme.colors.bgElevated
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? Theme.colors.accentHover : Theme.colors.borderSubtle

        Behavior on color {
            ColorAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
        }

        Rectangle {
            x: control.checked ? parent.width - width - 3 : 3
            anchors.verticalCenter: parent.verticalCenter
            width: 16
            height: 16
            radius: Theme.radius.pill
            color: control.checked ? Theme.colors.textOnAccent : Theme.colors.textSecondary

            Behavior on x {
                NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
            }
        }
    }

    contentItem: Text {
        text: control.text
        font.family: Theme.typography.familyUi
        font.pixelSize: Theme.typography.bodySize
        color: control.enabled ? Theme.colors.textPrimary : Theme.colors.textSecondary
        verticalAlignment: Text.AlignVCenter
        leftPadding: control.indicator.width + control.spacing
    }
}
