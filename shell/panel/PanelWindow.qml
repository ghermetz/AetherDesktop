pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Aether.DesignSystem
import Aether.Components

Window {
    id: panel

    height: 36
    flags: Qt.FramelessWindowHint
    color: "transparent"

    property string currentTimeText: ""

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            panel.currentTimeText = Qt.locale("fr_FR").toString(new Date(), "ddd d MMM  HH:mm")
        }
    }

    GlassBlur {
        targetWindow: panel
        enabled: !Theme.isHighContrast
        cornerRadius: 0
    }

    AetherGlassSurface {
        anchors.fill: parent
        cornerRadius: 0

        glassContent: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.spacing.lg
            anchors.rightMargin: Theme.spacing.lg
            spacing: Theme.spacing.md

            // Left: Aether branding + workspace pill
            RowLayout {
                spacing: Theme.spacing.sm
                Rectangle {
                    implicitWidth: 10
                    implicitHeight: 10
                    radius: Theme.radius.pill
                    color: Theme.colors.accentPrimary
                }
                Text {
                    text: qsTr("Aether")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.bodySize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }
            }

            Item { Layout.fillWidth: true }

            // Center: Clock
            Text {
                text: panel.currentTimeText
                font.family: Theme.typography.familyUi
                font.pixelSize: Theme.typography.bodySize
                font.weight: Font.Medium
                color: Theme.colors.textPrimary
            }

            Item { Layout.fillWidth: true }

            // Right: Theme toggle & Quit preview
            RowLayout {
                spacing: Theme.spacing.sm
                AetherButton {
                    implicitHeight: 24
                    text: Theme.isDark ? qsTr("Clair") : qsTr("Sombre")
                    variant: AetherButton.Variant.Ghost
                    onClicked: Theme.mode = Theme.isDark ? Theme.Mode.Light : Theme.Mode.Dark
                }
                AetherButton {
                    implicitHeight: 24
                    text: qsTr("Quitter")
                    variant: AetherButton.Variant.Ghost
                    onClicked: Qt.quit()
                }
            }
        }
    }
}
