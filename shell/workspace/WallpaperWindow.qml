pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Shapes
import Aether.DesignSystem
import Aether.Components

Window {
    id: bgWin

    property bool showIcons: true
    property int selectedIndex: -1

    flags: Qt.FramelessWindowHint
    color: Theme.colors.bgCanvas

    DesktopItemsModel {
        id: desktopModel
    }

    // Default procedural Aether Aurora wallpaper (GPU-accelerated radial halos, instant startup)
    Rectangle {
        anchors.fill: parent
        visible: AetherSettings.wallpaperPath.length === 0
        color: Theme.colors.bgCanvas

        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.isHighContrast ? Theme.colors.bgCanvas : (Theme.isDark ? "#070B16" : "#DBEAFE") }
            GradientStop { position: 0.48; color: Theme.isHighContrast ? Theme.colors.bgCanvas : (Theme.isDark ? "#0E1A32" : "#BFDBFE") }
            GradientStop { position: 1.0; color: Theme.isHighContrast ? Theme.colors.bgCanvas : (Theme.isDark ? "#131026" : "#E0E7FF") }
        }

        // Soft radial aurora halos (true radial falloff, no harsh circle edges)
        Shape {
            anchors.fill: parent
            visible: !Theme.isHighContrast
            antialiasing: true
            preferredRendererType: Shape.CurveRenderer

            // Top-left cyan/accent nebula glow
            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: bgWin.width * 0.14
                    centerY: bgWin.height * 0.16
                    focalX: centerX
                    focalY: centerY
                    centerRadius: Math.max(bgWin.width, bgWin.height) * 0.52
                    GradientStop { position: 0.0; color: Qt.alpha(Theme.colors.accentPrimary, Theme.isDark ? 0.34 : 0.28) }
                    GradientStop { position: 0.55; color: Qt.alpha(Theme.colors.accentHover, Theme.isDark ? 0.12 : 0.10) }
                    GradientStop { position: 1.0; color: "transparent" }
                }
                PathRectangle { x: 0; y: 0; width: bgWin.width; height: bgWin.height }
            }

            // Bottom-right indigo/violet aurora glow
            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: bgWin.width * 0.82
                    centerY: bgWin.height * 0.72
                    focalX: centerX
                    focalY: centerY
                    centerRadius: Math.max(bgWin.width, bgWin.height) * 0.56
                    GradientStop { position: 0.0; color: Theme.isDark ? Qt.rgba(99 / 255, 102 / 255, 241 / 255, 0.32) : Qt.rgba(139 / 255, 92 / 255, 246 / 255, 0.24) }
                    GradientStop { position: 0.6; color: Theme.isDark ? Qt.rgba(99 / 255, 102 / 255, 241 / 255, 0.10) : Qt.rgba(139 / 255, 92 / 255, 246 / 255, 0.08) }
                    GradientStop { position: 1.0; color: "transparent" }
                }
                PathRectangle { x: 0; y: 0; width: bgWin.width; height: bgWin.height }
            }

            // Horizon accent behind the taskbar/dock (enhances glass refraction)
            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: bgWin.width * 0.50
                    centerY: AetherSettings.dockPosition === "top" ? 0 : bgWin.height
                    focalX: centerX
                    focalY: centerY
                    centerRadius: bgWin.width * 0.42
                    GradientStop { position: 0.0; color: Qt.alpha(Theme.colors.accentPrimary, Theme.isDark ? 0.24 : 0.18) }
                    GradientStop { position: 1.0; color: "transparent" }
                }
                PathRectangle { x: 0; y: 0; width: bgWin.width; height: bgWin.height }
            }
        }
    }

    // Custom user wallpaper image (when set via AetherSettings.wallpaperPath)
    Image {
        anchors.fill: parent
        visible: AetherSettings.wallpaperPath.length > 0
        source: AetherSettings.wallpaperPath.length > 0
            ? (AetherSettings.wallpaperPath.startsWith("/")
                ? ("file://" + AetherSettings.wallpaperPath.split("/").map(encodeURIComponent).join("/"))
                : AetherSettings.wallpaperPath)
            : ""
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        smooth: true
    }

    // Desktop background click & context menu
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: function(mouse) {
            bgWin.selectedIndex = -1
            if (mouse.button === Qt.RightButton) {
                desktopMenu.popup()
            }
        }
    }

    // Desktop icons grid (~/Bureau or ~/Desktop) — shown on primary screen only
    GridView {
        id: iconGrid
        visible: bgWin.showIcons && desktopModel.count > 0
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing.lg
        anchors.rightMargin: Theme.spacing.lg
        anchors.topMargin: AetherSettings.dockPosition === "top"
            ? AetherSettings.dockHeight + AetherSettings.dockSideMargin + Theme.spacing.lg
            : Theme.spacing.lg
        anchors.bottomMargin: AetherSettings.dockPosition === "bottom"
            ? AetherSettings.dockHeight + AetherSettings.dockSideMargin + Theme.spacing.lg
            : Theme.spacing.lg
        flow: GridView.FlowTopToBottom
        cellWidth: 96
        cellHeight: 102
        clip: true
        interactive: true
        model: desktopModel

        delegate: Item {
            id: iconTile
            required property int index
            required property string name
            required property string filePath
            required property string iconName
            required property bool isDirectory
            required property bool isDesktopFile

            width: iconGrid.cellWidth
            height: iconGrid.cellHeight

            readonly property bool selected: bgWin.selectedIndex === iconTile.index
            readonly property bool hovered: tileMouse.containsMouse

            Rectangle {
                anchors.fill: parent
                anchors.margins: Theme.spacing.xs
                radius: Theme.radius.md
                color: iconTile.selected
                    ? Qt.alpha(Theme.colors.accentPrimary, 0.32)
                    : (iconTile.hovered ? Theme.colors.glassTint : "transparent")
                border.width: (iconTile.selected || iconTile.hovered) ? 1 : 0
                border.color: iconTile.selected ? Theme.colors.accentPrimary : Theme.colors.glassBorder

                Behavior on color {
                    ColorAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                }

                Column {
                    anchors.centerIn: parent
                    width: parent.width - Theme.spacing.sm
                    spacing: Theme.spacing.xs

                    Image {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 44
                        height: 44
                        sourceSize: Qt.size(48, 48)
                        source: "image://theme/" + iconTile.iconName
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        scale: iconTile.hovered ? 1.06 : 1.0
                        Behavior on scale {
                            NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                        }
                    }

                    // Legible label over any wallpaper (subtle dark shadow behind light text)
                    Item {
                        width: parent.width
                        height: labelText.implicitHeight

                        Text {
                            anchors.fill: parent
                            anchors.topMargin: 1
                            anchors.leftMargin: 1
                            text: iconTile.name
                            textFormat: Text.PlainText
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                            maximumLineCount: 2
                            elide: Text.ElideRight
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.captionSize
                            font.weight: Font.Medium
                            color: Qt.rgba(0, 0, 0, 0.72)
                            visible: Theme.isDark || AetherSettings.wallpaperPath.length > 0
                        }

                        Text {
                            id: labelText
                            anchors.left: parent.left
                            anchors.right: parent.right
                            text: iconTile.name
                            textFormat: Text.PlainText
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                            maximumLineCount: 2
                            elide: Text.ElideRight
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.captionSize
                            font.weight: Font.Medium
                            color: (Theme.isDark || AetherSettings.wallpaperPath.length > 0)
                                ? "#FFFFFF"
                                : Theme.colors.textPrimary
                        }
                    }
                }
            }

            MouseArea {
                id: tileMouse
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onClicked: function(mouse) {
                    bgWin.selectedIndex = iconTile.index
                    if (mouse.button === Qt.RightButton) {
                        tileMenu.popup()
                    }
                }
                onDoubleClicked: desktopModel.openIndex(iconTile.index)
            }

            Controls.Menu {
                id: tileMenu
                popupType: Controls.Popup.Window

                Controls.MenuItem {
                    text: qsTr("Ouvrir")
                    onTriggered: desktopModel.openIndex(iconTile.index)
                }
                Controls.MenuItem {
                    text: qsTr("Actualiser le bureau")
                    onTriggered: desktopModel.reload()
                }
            }
        }
    }

    Controls.Menu {
        id: desktopMenu
        popupType: Controls.Popup.Window

        Controls.MenuItem {
            text: qsTr("Vue d'ensemble des fenêtres (Super+W)")
            onTriggered: desktopModel.openOverview()
        }
        Controls.MenuItem {
            text: qsTr("Nouveau dossier")
            onTriggered: desktopModel.createFolder()
        }
        Controls.MenuSeparator {}
        Controls.MenuItem {
            text: qsTr("Ouvrir le terminal")
            onTriggered: AppLauncher.launch(["foot", "konsole"])
        }
        Controls.MenuItem {
            text: qsTr("Paramètres du bureau")
            onTriggered: AppLauncher.launch(["aether-settings"])
        }
        Controls.MenuItem {
            text: qsTr("Actualiser le bureau")
            onTriggered: desktopModel.reload()
        }
    }
}
