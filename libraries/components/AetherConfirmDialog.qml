pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Aether.DesignSystem

/**
 * Asks for confirmation before an action that ends the session or the machine, or destroys data.
 *
 *     confirmAction.confirm(qsTr("Éteindre ?"), qsTr("Les applications seront fermées."), function() { ... })
 */
AetherDialog {
    id: control

    property string message: ""
    property string confirmLabel: qsTr("Confirmer")
    property bool destructive: true
    property var pending: null

    function confirm(titleText, messageText, action) {
        control.title = titleText
        control.message = messageText
        control.pending = action
        control.open()
    }

    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside

    contentItem: Item {
        // Text.implicitWidth is read-only: the wrapper caps the dialog width and lets the text wrap.
        implicitWidth: Math.min(420, messageText.implicitWidth)
        implicitHeight: messageText.implicitHeight

        Text {
            id: messageText
            width: parent.width
            text: control.message
            font.family: Theme.typography.familyUi
            font.pixelSize: Theme.typography.bodySize
            color: Theme.colors.textSecondary
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
        }
    }

    footer: Item {
        implicitWidth: buttons.implicitWidth
        implicitHeight: buttons.implicitHeight

        RowLayout {
            id: buttons
            anchors.right: parent.right
            spacing: Theme.spacing.sm

            // Focus starts on the safe choice: Enter or Escape cancels.
            AetherButton {
                text: qsTr("Annuler")
                variant: AetherButton.Variant.Ghost
                focus: true
                onClicked: control.close()
            }
            AetherButton {
                text: control.confirmLabel
                variant: control.destructive ? AetherButton.Variant.Danger : AetherButton.Variant.Primary
                onClicked: {
                    const action = control.pending
                    control.pending = null
                    control.close()
                    if (typeof action === "function") {
                        action()
                    }
                }
            }
        }
    }
}
