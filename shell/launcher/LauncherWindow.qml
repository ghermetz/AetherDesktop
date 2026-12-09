pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import Aether.DesignSystem
import Aether.Components

Window {
    id: launcher

    width: 720
    height: 560
    flags: Qt.FramelessWindowHint
    color: "transparent"

    property bool wasActive: false
    property int openMenus: 0

    onVisibleChanged: {
        if (visible) {
            searchField.forceActiveFocus()
        }
    }
    onActiveChanged: {
        if (active) {
            wasActive = true
            searchField.forceActiveFocus()
        } else if (wasActive && openMenus === 0) {
            closeOnDeactivateTimer.restart()
        }
    }

    AetherConfirmDialog {
        id: confirmAction
    }

    Timer {
        id: closeOnDeactivateTimer
        interval: 60
        repeat: false
        onTriggered: {
            if (!launcher.active && launcher.openMenus === 0) {
                Qt.quit()
            }
        }
    }

    DesktopAppModel {
        id: appModel
    }

    readonly property var pinnedApps: [
        { name: "Fichiers", icon: "pcmanfm-qt", cmds: ["aether-files", "pcmanfm-qt", "nemo", "dolphin"] },
        { name: "Navigateur", icon: "firefox", cmds: ["firefox"] },
        { name: "Terminal", icon: "utilities-terminal", cmds: ["konsole", "foot", "alacritty", "kitty"] },
        { name: "Éditeur", icon: "kwrite", cmds: ["kwrite", "kate"] },
        { name: "Capture", icon: "spectacle", cmds: ["spectacle"] },
        { name: "Moniteur", icon: "utilities-system-monitor", cmds: ["plasma-systemmonitor"] },
        { name: "Logithèque", icon: "plasmadiscover", cmds: ["aether-store", "plasma-discover"] },
        { name: "Waydroid", icon: "waydroid", cmds: ["waydroid", "show-full-ui"] },
        { name: "Paramètres", icon: "preferences-system", cmds: ["aether-settings", "aether-control-panel"] }
    ]

    GlassBlur {
        targetWindow: launcher
        enabled: Theme.windowEffectEnabled && !Theme.isHighContrast
        cornerRadius: 16
    }

    AetherGlassSurface {
        anchors.fill: parent
        cornerRadius: 16

        Shortcut {
            sequence: "Escape"
            onActivated: Qt.quit()
        }

        glassContent: RowLayout {
            anchors.fill: parent
            anchors.margins: Theme.spacing.md
            spacing: Theme.spacing.md

            // 1. UKUI Far-Left Narrow Rail (User, Quick Shortcuts, Close)
            Rectangle {
                Layout.fillHeight: true
                implicitWidth: 50
                radius: Theme.radius.md
                color: Qt.rgba(1, 1, 1, 0.06)
                border.width: 1
                border.color: Theme.colors.glassBorder

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacing.xs
                    spacing: Theme.spacing.sm

                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: Theme.spacing.xs
                        implicitWidth: 34
                        implicitHeight: 34
                        radius: Theme.radius.pill
                        color: Theme.colors.accentPrimary
                        Text {
                            anchors.centerIn: parent
                            text: "A"
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.bodySize
                            font.weight: Font.Bold
                            color: Theme.colors.textOnAccent
                        }
                    }

                    Item { Layout.fillHeight: true }

                    Repeater {
                        model: [
                            { icon: "pcmanfm-qt", cmds: ["aether-files", "pcmanfm-qt", "dolphin"] },
                            { icon: "utilities-terminal", cmds: ["konsole", "foot"] },
                            { icon: "preferences-system", cmds: ["aether-settings", "aether-control-panel"] }
                        ]
                        delegate: Rectangle {
                            id: railBtn
                            required property var modelData
                            Layout.alignment: Qt.AlignHCenter
                            implicitWidth: 36
                            implicitHeight: 36
                            radius: Theme.radius.sm
                            color: railMouse.containsMouse ? Theme.colors.bgHover : "transparent"

                            Image {
                                anchors.centerIn: parent
                                width: 20
                                height: 20
                                sourceSize: Qt.size(20, 20)
                                source: "image://theme/" + railBtn.modelData.icon
                                fillMode: Image.PreserveAspectFit
                                smooth: true
                            }
                            MouseArea {
                                id: railMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: {
                                    AppLauncher.launch(railBtn.modelData.cmds)
                                    Qt.quit()
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.bottomMargin: Theme.spacing.xs
                        implicitWidth: 36
                        implicitHeight: 36
                        radius: Theme.radius.sm
                        color: (closeMouse.containsMouse || powerPopup.visible) ? Qt.alpha(Theme.colors.statusDanger, 0.35) : "transparent"

                        Text {
                            anchors.centerIn: parent
                            text: "⏻"
                            font.pixelSize: 15
                            color: Theme.colors.textPrimary
                        }
                        MouseArea {
                            id: closeMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: powerPopup.visible = !powerPopup.visible
                        }
                    }
                }
            }

            // 2. UKUI Middle Column: Search + All Installed PC / Flatpak / Waydroid Apps
            ColumnLayout {
                Layout.fillHeight: true
                implicitWidth: 270
                spacing: Theme.spacing.sm

                AetherTextField {
                    id: searchField
                    Layout.fillWidth: true
                    placeholderText: qsTr("Rechercher (%1 apps)...").arg(appModel.count)
                    focus: true
                    Component.onCompleted: forceActiveFocus()
                    onTextChanged: appModel.filterText = text
                    onAccepted: {
                        if (appModel.count > 0) {
                            appModel.launchIndex(0)
                            Qt.quit()
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing.xs

                    AetherButton {
                        Layout.fillWidth: true
                        implicitHeight: 26
                        text: qsTr("Toutes")
                        variant: !appModel.waydroidOnly ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                        onClicked: appModel.waydroidOnly = false
                    }
                    AetherButton {
                        Layout.fillWidth: true
                        implicitHeight: 26
                        text: qsTr("Waydroid")
                        variant: appModel.waydroidOnly ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                        onClicked: appModel.waydroidOnly = true
                    }
                }

                ListView {
                    id: allAppsList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 2
                    model: appModel

                    delegate: Rectangle {
                        id: listRow
                        required property int index
                        required property string appId
                        required property string name
                        required property string iconName
                        required property string execCommand
                        required property bool isWaydroid

                        readonly property bool pinned: AetherSettings.pinnedApps.some(function(a) { return a.id === listRow.appId })

                        function togglePin() {
                            if (listRow.pinned) {
                                AetherSettings.unpinApp(listRow.appId)
                            } else {
                                var exe = listRow.execCommand.split(" ")[0]
                                AetherSettings.pinApp(listRow.appId, listRow.name, listRow.iconName, [exe])
                            }
                        }

                        width: allAppsList.width
                        height: 38
                        radius: Theme.radius.sm
                        color: (rowMouse.containsMouse || pinMouse.containsMouse) ? Theme.colors.bgHover : "transparent"

                        MouseArea {
                            id: rowMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            onClicked: function(mouse) {
                                if (mouse.button === Qt.RightButton) {
                                    appRowMenu.popup()
                                } else {
                                    appModel.launchIndex(listRow.index)
                                    Qt.quit()
                                }
                            }
                        }

                        Controls.Menu {
                            id: appRowMenu
                            popupType: Controls.Popup.Window
                            onOpened: launcher.openMenus++
                            onClosed: launcher.openMenus = Math.max(0, launcher.openMenus - 1)
                            Controls.MenuItem {
                                text: qsTr("Ouvrir")
                                onTriggered: {
                                    appModel.launchIndex(listRow.index)
                                    Qt.quit()
                                }
                            }
                            Controls.MenuItem {
                                text: listRow.pinned ? qsTr("Désépingler de la barre des tâches") : qsTr("Épingler à la barre des tâches")
                                onTriggered: listRow.togglePin()
                            }
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacing.sm
                            anchors.rightMargin: Theme.spacing.sm
                            spacing: Theme.spacing.sm

                            Image {
                                Layout.preferredWidth: 24
                                Layout.preferredHeight: 24
                                sourceSize: Qt.size(24, 24)
                                source: listRow.iconName.length > 0
                                    ? ("image://theme/" + listRow.iconName)
                                    : "image://theme/application-x-executable"
                                fillMode: Image.PreserveAspectFit
                                smooth: true
                            }

                            Text {
                                Layout.fillWidth: true
                                text: listRow.name
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textPrimary
                                elide: Text.ElideRight
                            }

                            Rectangle {
                                visible: listRow.isWaydroid
                                implicitWidth: 16
                                implicitHeight: 16
                                radius: Theme.radius.pill
                                color: Theme.colors.statusSuccess
                                Text {
                                    anchors.centerIn: parent
                                    text: "A"
                                    font.pixelSize: 9
                                    font.weight: Font.Bold
                                    color: Theme.colors.textOnAccent
                                }
                            }

                            Rectangle {
                                visible: rowMouse.containsMouse || pinMouse.containsMouse || listRow.pinned
                                implicitWidth: 24
                                implicitHeight: 24
                                radius: Theme.radius.xs
                                color: pinMouse.containsMouse ? Theme.colors.bgPressed : "transparent"
                                Text {
                                    anchors.centerIn: parent
                                    text: listRow.pinned ? "★" : "☆"
                                    font.pixelSize: 13
                                    color: listRow.pinned ? Theme.colors.accentPrimary : Theme.colors.textSecondary
                                }
                                MouseArea {
                                    id: pinMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    onClicked: listRow.togglePin()
                                }
                                Controls.ToolTip {
                                    visible: pinMouse.containsMouse
                                    text: listRow.pinned ? qsTr("Désépingler de la barre des tâches") : qsTr("Épingler à la barre des tâches")
                                    delay: 200
                                    popupType: Controls.Popup.Window
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillHeight: true
                implicitWidth: 1
                color: Theme.colors.glassBorder
            }

            // 3. UKUI Right Column: Pinned Favorite Tiles
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Theme.spacing.sm

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: qsTr("Favoris & Épinglées")
                        font.family: Theme.typography.familyUi
                        font.pixelSize: Theme.typography.titleMediumSize
                        font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    Item { Layout.fillWidth: true }
                    AetherButton {
                        implicitHeight: 26
                        text: qsTr("Échap")
                        variant: AetherButton.Variant.Ghost
                        onClicked: Qt.quit()
                    }
                }

                GridView {
                    id: favGrid
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    cellWidth: Math.floor(width / 3)
                    cellHeight: 96
                    model: launcher.pinnedApps

                    delegate: Item {
                        id: favTile
                        required property var modelData
                        width: favGrid.cellWidth
                        height: favGrid.cellHeight

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 4
                            radius: Theme.radius.md
                            color: favMouse.containsMouse ? Theme.colors.bgHover : Qt.rgba(1, 1, 1, 0.05)
                            border.width: 1
                            border.color: favMouse.containsMouse ? Theme.colors.glassBorder : "transparent"

                            ColumnLayout {
                                anchors.centerIn: parent
                                spacing: Theme.spacing.xs

                                Image {
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.preferredWidth: 42
                                    Layout.preferredHeight: 42
                                    sourceSize: Qt.size(42, 42)
                                    source: "image://theme/" + favTile.modelData.icon
                                    fillMode: Image.PreserveAspectFit
                                    smooth: true
                                    scale: favMouse.containsMouse ? 1.10 : 1.0

                                    Behavior on scale {
                                        NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                                    }
                                }

                                Text {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: favTile.modelData.name
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textPrimary
                                    elide: Text.ElideRight
                                }
                            }

                            MouseArea {
                                id: favMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: {
                                    if (favTile.modelData.cmds[0] === "waydroid") {
                                        AppLauncher.launch(["waydroid"], ["show-full-ui"])
                                    } else {
                                        AppLauncher.launch(favTile.modelData.cmds)
                                    }
                                    Qt.quit()
                                }
                            }
                        }
                    }
                }
            }
        }

        // Power / Session Menu Popup (Se déconnecter, Verrouiller, Veille, Redémarrer, Éteindre)
        AetherCard {
            id: powerPopup
            visible: false
            elevated: true
            x: 68
            y: parent.height - height - Theme.spacing.md
            width: 210
            height: powerCol.implicitHeight + Theme.spacing.md * 2
            contentPadding: Theme.spacing.sm

            ColumnLayout {
                id: powerCol
                anchors.fill: parent
                spacing: 4

                Repeater {
                    model: [
                        { label: "Se déconnecter", action: "logout", danger: false },
                        { label: "Verrouiller", action: "lock", danger: false },
                        { label: "Mettre en veille", action: "suspend", danger: false },
                        { label: "Redémarrer", action: "reboot", danger: false },
                        { label: "Éteindre", action: "poweroff", danger: true }
                    ]
                    delegate: AetherButton {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 32
                        text: modelData.label
                        variant: modelData.danger ? AetherButton.Variant.Danger : AetherButton.Variant.Ghost
                        onClicked: {
                            if (modelData.action === "lock") {
                                AppLauncher.lockSession()
                                Qt.quit()
                                return
                            }
                            // Every other entry ends the session or the machine: confirm it first.
                            const actions = {
                                logout: [qsTr("Se déconnecter ?"), qsTr("Toutes les applications ouvertes seront fermées."), function() { AppLauncher.logoutSession() }],
                                suspend: [qsTr("Mettre en veille ?"), qsTr("L'ordinateur se réveillera à la prochaine action sur le clavier ou la souris."), function() { AppLauncher.suspendSystem() }],
                                reboot: [qsTr("Redémarrer ?"), qsTr("Les applications ouvertes seront fermées."), function() { AppLauncher.rebootSystem() }],
                                poweroff: [qsTr("Éteindre ?"), qsTr("Les applications ouvertes seront fermées."), function() { AppLauncher.powerOffSystem() }]
                            }
                            const action = actions[modelData.action]
                            confirmAction.confirm(action[0], action[1], function() { action[2](); Qt.quit() })
                        }
                    }
                }
            }
        }
    }
}
