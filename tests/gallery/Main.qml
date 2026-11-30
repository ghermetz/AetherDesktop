pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import QtQuick.Window
import Aether.DesignSystem
import Aether.Components

Window {
    id: window

    width: 780
    height: 560
    minimumWidth: 540
    minimumHeight: 420
    visible: true
    title: qsTr("Système de Design Aether — Galerie")
    color: "transparent"

    property bool glassWindowEnabled: true

    GlassBlur {
        targetWindow: window
        enabled: window.glassWindowEnabled && !Theme.isHighContrast
        cornerRadius: 0
    }

    Rectangle {
        anchors.fill: parent
        color: window.glassWindowEnabled ? Theme.colors.glassTint : Theme.colors.bgCanvas
        Behavior on color {
            ColorAnimation { duration: Theme.motion.normal; easing.type: Easing.OutCubic }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing.xl
        spacing: Theme.spacing.lg

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.md

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing.xs

                Text {
                    text: qsTr("Aether Design System")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.displaySize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                Text {
                    text: qsTr("Aperçu interactif des tokens et composants (M1)")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.bodySize
                    color: Theme.colors.textSecondary
                }
            }

            AetherButton {
                text: qsTr("Sombre")
                variant: Theme.mode === Theme.Mode.Dark ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                onClicked: Theme.mode = Theme.Mode.Dark
            }
            AetherButton {
                text: qsTr("Clair")
                variant: Theme.mode === Theme.Mode.Light ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                onClicked: Theme.mode = Theme.Mode.Light
            }
            AetherButton {
                text: qsTr("Contraste élevé")
                variant: Theme.mode === Theme.Mode.HighContrast ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                onClicked: Theme.mode = Theme.Mode.HighContrast
            }
        }

        // Controls Card
        AetherCard {
            Layout.fillWidth: true
            Layout.preferredHeight: controlsCol.implicitHeight + Theme.spacing.lg * 2

            ColumnLayout {
                id: controlsCol
                anchors.fill: parent
                spacing: Theme.spacing.md

                Text {
                    text: qsTr("Boutons & Actions")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.titleMediumSize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                RowLayout {
                    spacing: Theme.spacing.sm
                    AetherButton { text: qsTr("Principal"); variant: AetherButton.Variant.Primary }
                    AetherButton { text: qsTr("Secondaire"); variant: AetherButton.Variant.Secondary }
                    AetherButton { text: qsTr("Fantôme"); variant: AetherButton.Variant.Ghost }
                    AetherButton { text: qsTr("Danger"); variant: AetherButton.Variant.Danger }
                    AetherButton { text: qsTr("Désactivé"); enabled: false }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing.lg

                    AetherTextField {
                        Layout.fillWidth: true
                        placeholderText: qsTr("Rechercher ou saisir une valeur...")
                    }

                    AetherSwitch {
                        text: qsTr("Effet Verre")
                        checked: window.glassWindowEnabled
                        onToggled: window.glassWindowEnabled = checked
                    }

                    AetherSwitch {
                        text: qsTr("Réduire les animations")
                        checked: Theme.reducedMotion
                        onToggled: Theme.reducedMotion = checked
                    }

                    AetherButton {
                        text: qsTr("Ouvrir dialogue")
                        variant: AetherButton.Variant.Secondary
                        onClicked: sampleDialog.open()
                    }
                }

                // Deepin-style Transparency Slider
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing.md

                    Text {
                        text: qsTr("Transparence")
                        font.family: Theme.typography.familyUi
                        font.pixelSize: Theme.typography.bodySize
                        color: Theme.colors.textSecondary
                    }

                    Controls.Slider {
                        Layout.fillWidth: true
                        from: 0.12
                        to: 0.95
                        value: Theme.glassOpacity
                        onMoved: Theme.glassOpacity = value
                    }

                    Text {
                        text: Theme.glassOpacity.toFixed(2)
                        font.family: Theme.typography.familyMono
                        font.pixelSize: Theme.typography.bodySize
                        color: Theme.colors.textPrimary
                    }
                }
            }
        }

        // Palette Preview Card
        AetherCard {
            Layout.fillWidth: true
            Layout.fillHeight: true
            elevated: true

            ColumnLayout {
                anchors.fill: parent
                spacing: Theme.spacing.md

                Text {
                    text: qsTr("Couleurs Sémantiques")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.titleMediumSize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                RowLayout {
                    spacing: Theme.spacing.md
                    Repeater {
                        model: [
                            { name: "Accent", color: Theme.colors.accentPrimary },
                            { name: "Succès", color: Theme.colors.statusSuccess },
                            { name: "Attention", color: Theme.colors.statusWarning },
                            { name: "Danger", color: Theme.colors.statusDanger }
                        ]
                        delegate: ColumnLayout {
                            required property var modelData
                            spacing: Theme.spacing.xs
                            Rectangle {
                                width: 56
                                height: 36
                                radius: Theme.radius.sm
                                color: modelData.color
                                border.width: 1
                                border.color: Theme.colors.borderSubtle
                            }
                            Text {
                                text: modelData.name
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.captionSize
                                color: Theme.colors.textSecondary
                                Layout.alignment: Qt.AlignHCenter
                            }
                        }
                    }
                }
            }
        }
    }

    AetherDialog {
        id: sampleDialog
        title: qsTr("Dialogue Aether")
        width: 380

        ColumnLayout {
            spacing: Theme.spacing.lg
            Text {
                text: qsTr("Ceci est une fenêtre modale utilisant Aether.DesignSystem.")
                font.family: Theme.typography.familyUi
                font.pixelSize: Theme.typography.bodySize
                color: Theme.colors.textSecondary
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: Theme.spacing.sm
                AetherButton {
                    text: qsTr("Fermer")
                    variant: AetherButton.Variant.Primary
                    onClicked: sampleDialog.close()
                }
            }
        }
    }
}
