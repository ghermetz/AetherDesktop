pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Aether.DesignSystem

T.Dialog {
    id: control

    modal: true
    anchors.centerIn: T.Overlay.overlay
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside

    padding: Theme.spacing.xl

    T.Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    background: Rectangle {
        color: Theme.colors.bgElevated
        radius: Theme.radius.md
        border.width: 1
        border.color: Theme.colors.borderSubtle
    }

    header: Text {
        visible: control.title.length > 0
        text: control.title
        font.family: Theme.typography.familyUi
        font.pixelSize: Theme.typography.titleMediumSize
        font.weight: Font.DemiBold
        color: Theme.colors.textPrimary
        leftPadding: Theme.spacing.xl
        rightPadding: Theme.spacing.xl
        topPadding: Theme.spacing.lg
        Accessible.role: Accessible.Heading
        Accessible.name: control.title
    }
}
