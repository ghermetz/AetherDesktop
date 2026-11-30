pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Aether.DesignSystem
import Aether.Components

Window {
    id: snapWin

    width: 660
    height: 220
    flags: Qt.FramelessWindowHint
    color: "transparent"

    SnapController {
        id: snapController
    }

    function pickLayout(layoutId) {
        snapController.applyLayout(layoutId)
        Qt.quit()
    }

    GlassBlur {
        targetWindow: snapWin
        enabled: Theme.windowEffectEnabled && !Theme.isHighContrast
        cornerRadius: 16
    }

    AetherGlassSurface {
        anchors.fill: parent
        cornerRadius: 16

        Shortcut { sequence: "Escape"; onActivated: Qt.quit() }
        Shortcut { sequence: "1"; onActivated: snapWin.pickLayout(SnapController.TwoColumns) }
        Shortcut { sequence: "2"; onActivated: snapWin.pickLayout(SnapController.MainPlusTwo) }
        Shortcut { sequence: "3"; onActivated: snapWin.pickLayout(SnapController.ThreeColumns) }
        Shortcut { sequence: "4"; onActivated: snapWin.pickLayout(SnapController.FourCorners) }
        Shortcut { sequence: "5"; onActivated: snapWin.pickLayout(SnapController.CenterFocus) }

        glassContent: ColumnLayout {
            anchors.fill: parent
            anchors.margins: Theme.spacing.lg
            spacing: Theme.spacing.md

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: qsTr("Dispositions des fenêtres (touches 1–5 ou Échap)")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.titleMediumSize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }
                Item { Layout.fillWidth: true }
                AetherButton {
                    implicitHeight: 26
                    text: qsTr("✕")
                    variant: AetherButton.Variant.Ghost
                    onClicked: Qt.quit()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Theme.spacing.md

                Repeater {
                    model: [
                        {
                            id: SnapController.TwoColumns,
                            label: "1 · 2 colonnes",
                            zones: [[0, 0, 0.48, 1], [0.52, 0, 0.48, 1]]
                        },
                        {
                            id: SnapController.MainPlusTwo,
                            label: "2 · 3 fenêtres",
                            zones: [[0, 0, 0.54, 1], [0.58, 0, 0.42, 0.47], [0.58, 0.53, 0.42, 0.47]]
                        },
                        {
                            id: SnapController.ThreeColumns,
                            label: "3 · 3 colonnes",
                            zones: [[0, 0, 0.31, 1], [0.345, 0, 0.31, 1], [0.69, 0, 0.31, 1]]
                        },
                        {
                            id: SnapController.FourCorners,
                            label: "4 · 4 coins (2×2)",
                            zones: [[0, 0, 0.48, 0.47], [0.52, 0, 0.48, 0.47], [0, 0.53, 0.48, 0.47], [0.52, 0.53, 0.48, 0.47]]
                        },
                        {
                            id: SnapController.CenterFocus,
                            label: "5 · Focus central",
                            zones: [[0, 0, 0.23, 1], [0.26, 0, 0.48, 1], [0.77, 0, 0.23, 1]]
                        }
                    ]

                    delegate: Rectangle {
                        id: card
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: Theme.radius.md
                        color: cardMouse.containsMouse ? Theme.colors.bgHover : Qt.rgba(1, 1, 1, 0.06)
                        border.width: 1
                        border.color: cardMouse.containsMouse ? Theme.colors.accentPrimary : Theme.colors.glassBorder

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: Theme.spacing.sm
                            spacing: Theme.spacing.xs

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true

                                Repeater {
                                    model: card.modelData.zones
                                    delegate: Rectangle {
                                        required property var modelData
                                        x: modelData[0] * parent.width
                                        y: modelData[1] * parent.height
                                        width: modelData[2] * parent.width
                                        height: modelData[3] * parent.height
                                        radius: 4
                                        color: cardMouse.containsMouse
                                            ? Qt.rgba(59 / 255, 130 / 255, 246 / 255, 0.45)
                                            : Qt.rgba(1, 1, 1, 0.16)
                                        border.width: 1
                                        border.color: Theme.colors.glassBorder
                                    }
                                }
                            }

                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: card.modelData.label
                                font.family: Theme.typography.familyUi
                                font.pixelSize: 11
                                font.weight: Font.Medium
                                color: Theme.colors.textPrimary
                            }
                        }

                        MouseArea {
                            id: cardMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: snapWin.pickLayout(card.modelData.id)
                        }
                    }
                }
            }
        }
    }
}
