pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Aether.DesignSystem

T.TextField {
    id: control

    implicitWidth: 240
    implicitHeight: 36

    leftPadding: Theme.spacing.md
    rightPadding: Theme.spacing.md
    topPadding: Theme.spacing.xs
    bottomPadding: Theme.spacing.xs

    font.family: Theme.typography.familyUi
    font.pixelSize: Theme.typography.bodySize
    color: Theme.colors.textPrimary
    placeholderTextColor: Theme.colors.textSecondary
    selectionColor: Theme.colors.accentPrimary
    selectedTextColor: Theme.colors.textOnAccent

    Accessible.role: Accessible.EditableText
    Accessible.name: control.placeholderText

    // QtQuick.Templates draws no placeholder by itself (a styled Controls.TextField does): without this item
    // every field of the desktop, such as the search boxes, looked empty and unlabeled.
    Text {
        x: control.leftPadding
        y: control.topPadding
        width: control.width - control.leftPadding - control.rightPadding
        height: control.height - control.topPadding - control.bottomPadding
        text: control.placeholderText
        font: control.font
        color: control.placeholderTextColor
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        visible: control.length === 0 && control.preeditText.length === 0
    }

    background: Rectangle {
        radius: Theme.radius.sm
        color: Theme.colors.bgElevated
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? Theme.colors.accentPrimary : Theme.colors.borderSubtle

        Behavior on border.color {
            ColorAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
        }
    }
}
