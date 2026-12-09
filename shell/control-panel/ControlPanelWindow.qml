pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import Aether.DesignSystem
import Aether.Components

Window {
    id: panel

    width: 430
    flags: Qt.FramelessWindowHint
    color: "transparent"

    property string timeText: ""
    property string dateText: ""
    property bool wasActive: false
    property int currentPage: typeof initialPanelPage !== "undefined" ? initialPanelPage : 0

    onActiveChanged: {
        if (active) {
            wasActive = true
        } else if (wasActive) {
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
            if (!panel.active) {
                Qt.quit()
            }
        }
    }
    // 0=Navigation, 1=Personnalisation, 2=Notifications, 3=Réseau & Wi-Fi, 4=Son, 5=Calendrier & Média, 6=Bluetooth
    property int calYear: (new Date()).getFullYear()
    property int calMonth: (new Date()).getMonth() // 0-11

    function monthDaysModel(year, month) {
        var first = new Date(year, month, 1)
        var startOffset = (first.getDay() + 6) % 7 // Monday = 0
        var daysInMonth = new Date(year, month + 1, 0).getDate()
        var today = new Date()
        var isCurrentMonth = (today.getFullYear() === year && today.getMonth() === month)
        var cells = []
        for (var i = 0; i < 42; ++i) {
            var dayNum = i - startOffset + 1
            if (dayNum >= 1 && dayNum <= daysInMonth) {
                cells.push({ day: dayNum, isToday: isCurrentMonth && dayNum === today.getDate() })
            } else {
                cells.push({ day: 0, isToday: false })
            }
        }
        return cells
    }

    SystemTrayBackend {
        id: trayBackend
        Component.onCompleted: {
            if (panel.currentPage === 3) scanWifi()
            if (panel.currentPage === 4) refreshAudio()
            if (panel.currentPage === 6) refreshBluetooth()
        }
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            var now = new Date()
            var loc = Qt.locale()
            panel.timeText = loc.toString(now, loc.timeFormat(Locale.ShortFormat))
            panel.dateText = loc.toString(now, loc.dateFormat(Locale.LongFormat))
        }
    }

    GlassBlur {
        targetWindow: panel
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
            spacing: 0

            // 1. Deepin / UbuntuDDE Left Vertical Icon Rail inside the Right Drawer
            Rectangle {
                Layout.fillHeight: true
                implicitWidth: 48
                color: Qt.rgba(0, 0, 0, Theme.isDark ? 0.22 : 0.06)

                ColumnLayout {
                    anchors.fill: parent
                    anchors.topMargin: Theme.spacing.md
                    anchors.bottomMargin: Theme.spacing.md
                    spacing: Theme.spacing.sm

                    Repeater {
                        model: [
                            { page: 0, icon: "applications", tip: "Navigation" },
                            { page: 5, icon: "calendar", tip: "Calendrier & Média" },
                            { page: 1, icon: "appearance", tip: "Personnalisation" },
                            { page: 3, icon: "network", tip: "Réseau & Wi-Fi" },
                            { page: 6, icon: "bluetooth", tip: "Bluetooth" },
                            { page: 4, icon: "audio", tip: "Son (Sorties & Entrées)" },
                            { page: 2, icon: "notifications", tip: "Notifications & Session" }
                        ]

                        delegate: Rectangle {
                            id: railBtn
                            required property var modelData
                            Layout.alignment: Qt.AlignHCenter
                            implicitWidth: 36
                            implicitHeight: 36
                            radius: Theme.radius.sm
                            color: panel.currentPage === modelData.page
                                ? Theme.colors.accentPrimary
                                : (railMouse.containsMouse ? Theme.colors.bgHover : "transparent")

                            AetherIcon {
                                anchors.centerIn: parent
                                name: railBtn.modelData.icon
                                size: 18
                                color: panel.currentPage === railBtn.modelData.page ? Theme.colors.textOnAccent : Theme.colors.textPrimary
                            }

                            // Unread notification counter on the rail icon
                            Rectangle {
                                visible: railBtn.modelData.page === 2 && trayBackend.notificationCount > 0
                                anchors.top: parent.top
                                anchors.right: parent.right
                                anchors.topMargin: -2
                                anchors.rightMargin: -2
                                implicitWidth: Math.max(16, railNotifTxt.implicitWidth + 6)
                                implicitHeight: 16
                                radius: Theme.radius.pill
                                color: Theme.colors.statusDanger
                                Text {
                                    id: railNotifTxt
                                    anchors.centerIn: parent
                                    text: trayBackend.notificationCount > 99 ? "99+" : trayBackend.notificationCount.toString()
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: 9
                                    font.weight: Font.Bold
                                    color: Theme.colors.textOnAccent
                                }
                            }

                            MouseArea {
                                id: railMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: {
                                    panel.currentPage = railBtn.modelData.page
                                    if (railBtn.modelData.page === 3) {
                                        trayBackend.refreshNetwork()
                                        trayBackend.scanWifi()
                                    } else if (railBtn.modelData.page === 4) {
                                        trayBackend.refreshAudio()
                                    } else if (railBtn.modelData.page === 5 || railBtn.modelData.page === 0) {
                                        trayBackend.refreshMedia()
                                    } else if (railBtn.modelData.page === 6) {
                                        trayBackend.refreshBluetooth()
                                    }
                                }
                            }

                            Controls.ToolTip {
                                visible: railMouse.containsMouse
                                text: railBtn.modelData.tip
                                delay: 200
                                popupType: Controls.Popup.Window
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    // Open full aether-settings
                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: 36
                        implicitHeight: 36
                        radius: Theme.radius.sm
                        color: fullSetMouse.containsMouse ? Theme.colors.bgHover : "transparent"
                        AetherIcon {
                            anchors.centerIn: parent
                            name: "settings"
                            size: 18
                            color: Theme.colors.textPrimary
                        }
                        MouseArea {
                            id: fullSetMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                AppLauncher.launch(["aether-settings"])
                                Qt.quit()
                            }
                        }
                        Controls.ToolTip {
                            visible: fullSetMouse.containsMouse
                            text: qsTr("Tous les paramètres")
                            delay: 200
                            popupType: Controls.Popup.Window
                        }
                    }
                }
            }

            Rectangle { Layout.fillHeight: true; implicitWidth: 1; color: Theme.colors.glassBorder }

            // 2. Main Drawer Content
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: Theme.spacing.lg
                spacing: Theme.spacing.md

                // Header: Avatar + Clock + Date + Close
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing.md

                    Rectangle {
                        implicitWidth: 40
                        implicitHeight: 40
                        radius: Theme.radius.pill
                        color: Theme.colors.accentPrimary
                        Text {
                            anchors.centerIn: parent
                            text: "A"
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.titleMediumSize
                            font.weight: Font.Bold
                            color: Theme.colors.textOnAccent
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Text {
                            text: panel.timeText
                            font.family: Theme.typography.familyUi
                            font.pixelSize: 28
                            font.weight: Font.Light
                            color: Theme.colors.textPrimary
                        }
                        Text {
                            text: panel.dateText
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.captionSize
                            color: Theme.colors.textSecondary
                        }
                    }

                    AetherButton {
                        implicitHeight: 28
                        text: qsTr("✕")
                        variant: AetherButton.Variant.Ghost
                        onClicked: Qt.quit()
                    }
                }

                // Section Title
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: {
                        switch (panel.currentPage) {
                        case 1: return qsTr("Personnalisation")
                        case 2: return qsTr("Notifications & Session")
                        case 3: return qsTr("Réseau & Wi-Fi")
                        case 4: return qsTr("Son — Sorties & Entrées")
                        case 5: return qsTr("Calendrier & Média")
                        case 6: return qsTr("Bluetooth")
                        default: return qsTr("Navigation")
                        }
                    }
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.bodySize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textSecondary
                }

                // Page 0: Recent Notifications summary + Deepin 3x4 Grid
                ColumnLayout {
                    visible: panel.currentPage === 0
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Theme.spacing.sm

                    // Live notifications summary directly visible when opening the right panel
                    AetherCard {
                        visible: trayBackend.notificationCount > 0
                        Layout.fillWidth: true
                        Layout.preferredHeight: homeNotifCol.implicitHeight + Theme.spacing.md * 2
                        elevated: true

                        ColumnLayout {
                            id: homeNotifCol
                            anchors.fill: parent
                            spacing: Theme.spacing.xs

                            RowLayout {
                                Layout.fillWidth: true
                                AetherIcon {
                                    name: "notifications"
                                    size: 14
                                    color: Theme.colors.accentPrimary
                                }
                                Text {
                                    text: qsTr("Notifications (%1)").arg(trayBackend.notificationCount)
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.captionSize
                                    font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary
                                }
                                Item { Layout.fillWidth: true }
                                AetherButton {
                                    implicitHeight: 22
                                    text: qsTr("Voir tout")
                                    variant: AetherButton.Variant.Ghost
                                    onClicked: panel.currentPage = 2
                                }
                            }

                            Repeater {
                                model: Math.min(2, trayBackend.notifications.length)
                                delegate: Rectangle {
                                    id: previewRow
                                    required property int index
                                    readonly property var item: trayBackend.notifications[previewRow.index]
                                    Layout.fillWidth: true
                                    implicitHeight: 34
                                    radius: Theme.radius.xs
                                    color: previewMouse.containsMouse ? Theme.colors.bgHover : Theme.colors.bgSurface

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: Theme.spacing.xs
                                        anchors.rightMargin: Theme.spacing.xs
                                        spacing: Theme.spacing.xs

                                        Rectangle {
                                            implicitWidth: 3
                                            implicitHeight: 20
                                            radius: Theme.radius.pill
                                            color: (previewRow.item && previewRow.item.urgency === 2)
                                                ? Theme.colors.statusDanger
                                                : Theme.colors.accentPrimary
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: previewRow.item
                                                ? (previewRow.item.appName + (previewRow.item.summary ? (" — " + previewRow.item.summary) : ""))
                                                : ""
                                            textFormat: Text.PlainText
                                            font.family: Theme.typography.familyUi
                                            font.pixelSize: Theme.typography.captionSize
                                            color: Theme.colors.textPrimary
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: previewRow.item ? (previewRow.item.time || "") : ""
                                            font.family: Theme.typography.familyUi
                                            font.pixelSize: 10
                                            color: Theme.colors.textSecondary
                                        }
                                    }

                                    MouseArea {
                                        id: previewMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        onClicked: panel.currentPage = 2
                                    }
                                }
                            }
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        columns: 3
                        columnSpacing: 1
                        rowSpacing: 1

                    Repeater {
                        model: [
                            { title: "Comptes", icon: "user", page: -1, cmd: "aether-settings", args: ["--page=5"] },
                            { title: "Écrans", icon: "display", page: -1, cmd: "aether-settings", args: ["--page=2"] },
                            { title: "Logithèque", icon: "store", page: -1, cmd: "aether-store", args: [] },
                            { title: "Apparence", icon: "appearance", page: 1, cmd: "", args: [] },
                            { title: "Réseau", icon: "network", page: 3, cmd: "", args: [] },
                            { title: "Bluetooth", icon: "bluetooth", page: 6, cmd: "", args: [] },
                            { title: "Son", icon: "audio", page: 4, cmd: "", args: [] },
                            { title: "Barre & Dock", icon: "dock", page: -1, cmd: "aether-settings", args: ["--page=1"] },
                            { title: "Capture", icon: "camera", page: -1, cmd: "spectacle", args: [] },
                            { title: "Dispositions", icon: "layout", page: -1, cmd: "aether-snap-layouts", args: [] },
                            { title: "Clavier", icon: "keyboard", page: -1, cmd: "aether-settings", args: ["--page=4"] },
                            { title: "Terminal", icon: "terminal", page: -1, cmd: "konsole", args: [] }
                        ]

                        delegate: Rectangle {
                            id: navTile
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: Theme.radius.xs
                            color: tileMouse.containsMouse ? Theme.colors.bgHover : Theme.colors.bgSurface
                            border.width: 1
                            border.color: Theme.colors.borderSubtle

                            ColumnLayout {
                                anchors.centerIn: parent
                                spacing: 6
                                AetherIcon {
                                    Layout.alignment: Qt.AlignHCenter
                                    name: navTile.modelData.icon
                                    size: 24
                                    color: Theme.colors.accentPrimary
                                }
                                Text {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: navTile.modelData.title
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.bodySize
                                    color: Theme.colors.textPrimary
                                }
                            }

                            MouseArea {
                                id: tileMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: {
                                    if (navTile.modelData.page >= 0) {
                                        panel.currentPage = navTile.modelData.page
                                        if (navTile.modelData.page === 3) { trayBackend.refreshNetwork(); trayBackend.scanWifi() }
                                        if (navTile.modelData.page === 4) { trayBackend.refreshAudio() }
                                    } else if (navTile.modelData.cmd === "konsole") {
                                        AppLauncher.launch(["konsole", "foot"])
                                        Qt.quit()
                                    } else {
                                        AppLauncher.launch([navTile.modelData.cmd], navTile.modelData.args)
                                        Qt.quit()
                                    }
                                }
                            }
                        }
                    }
                    }
                }

                // Page 1: Personnalisation
                ColumnLayout {
                    visible: panel.currentPage === 1
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Theme.spacing.md

                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: persoCol.implicitHeight + Theme.spacing.lg * 2
                        ColumnLayout {
                            id: persoCol
                            anchors.fill: parent
                            spacing: Theme.spacing.sm

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing.xs
                                AetherButton {
                                    Layout.fillWidth: true; implicitHeight: 30; text: qsTr("Sombre")
                                    variant: Theme.mode === Theme.Mode.Dark ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                    onClicked: Theme.mode = Theme.Mode.Dark
                                }
                                AetherButton {
                                    Layout.fillWidth: true; implicitHeight: 30; text: qsTr("Clair")
                                    variant: Theme.mode === Theme.Mode.Light ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                    onClicked: Theme.mode = Theme.Mode.Light
                                }
                            }

                            AetherSwitch {
                                text: qsTr("Effet de flou verre")
                                checked: Theme.windowEffectEnabled
                                onToggled: Theme.windowEffectEnabled = checked
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing.xs
                                AetherButton {
                                    Layout.fillWidth: true; implicitHeight: 28; text: qsTr("Barre complète")
                                    variant: AetherSettings.dockFullWidth ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                    onClicked: AetherSettings.dockFullWidth = true
                                }
                                AetherButton {
                                    Layout.fillWidth: true; implicitHeight: 28; text: qsTr("Dock pilule")
                                    variant: !AetherSettings.dockFullWidth ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                    onClicked: AetherSettings.dockFullWidth = false
                                }
                            }

                            AetherSwitch {
                                text: qsTr("Logo de la distribution")
                                checked: AetherSettings.useDistroLogo
                                onToggled: AetherSettings.useDistroLogo = checked
                            }
                        }
                    }
                    Item { Layout.fillHeight: true }
                }

                // Page 2: Notifications & Session
                ColumnLayout {
                    visible: panel.currentPage === 2
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Theme.spacing.sm

                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 48
                        RowLayout {
                            anchors.fill: parent
                            AetherSwitch {
                                text: qsTr("Ne pas déranger")
                                checked: trayBackend.doNotDisturb
                                onToggled: trayBackend.doNotDisturb = checked
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing.xs
                        Text {
                            text: qsTr("Notifications (%1)").arg(trayBackend.notificationCount)
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.bodySize
                            font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                        Item { Layout.fillWidth: true }
                        AetherButton {
                            implicitHeight: 24
                            text: qsTr("Vérifier MAJ")
                            variant: AetherButton.Variant.Ghost
                            onClicked: trayBackend.checkSystemUpdates()
                        }
                        AetherButton {
                            visible: trayBackend.notificationCount > 0
                            implicitHeight: 24
                            text: qsTr("Tout effacer")
                            variant: AetherButton.Variant.Ghost
                            onClicked: trayBackend.clearNotifications()
                        }
                    }

                    ColumnLayout {
                        visible: trayBackend.notificationCount === 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: Theme.spacing.xs

                        Item { Layout.fillHeight: true }
                        AetherIcon {
                            Layout.alignment: Qt.AlignHCenter
                            name: "notifications"
                            size: 32
                            color: Theme.colors.textSecondary
                            opacity: 0.65
                        }
                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: qsTr("Aucune notification")
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.bodySize
                            font.weight: Font.Medium
                            color: Theme.colors.textPrimary
                        }
                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            text: qsTr("Toutes les notifications système et des applications apparaîtront ici.")
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.captionSize
                            color: Theme.colors.textSecondary
                        }
                        Item { Layout.fillHeight: true }
                    }

                    ListView {
                        visible: trayBackend.notificationCount > 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: Theme.spacing.xs
                        model: trayBackend.notifications
                        delegate: AetherCard {
                            id: notifCard
                            required property var modelData
                            readonly property int urgency: notifCard.modelData.urgency !== undefined ? notifCard.modelData.urgency : 1
                            readonly property string iconId: notifCard.modelData.appIcon || ""
                            readonly property var actionItems: notifCard.modelData.actions || []
                            width: ListView.view.width
                            height: Math.max(64, notifRow.implicitHeight + Theme.spacing.sm * 2)
                            elevated: true

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    if (notifCard.modelData.hasDefaultAction) {
                                        trayBackend.invokeNotificationAction(notifCard.modelData.id, "default")
                                    } else if ((notifCard.modelData.desktopEntry || "").length > 0) {
                                        AppLauncher.launchDesktopApp(notifCard.modelData.desktopEntry)
                                    }
                                }
                            }

                            RowLayout {
                                id: notifRow
                                anchors.fill: parent
                                spacing: Theme.spacing.sm

                                // Urgency stripe (red for critical, accent for normal, subtle for low)
                                Rectangle {
                                    Layout.fillHeight: true
                                    implicitWidth: 3
                                    radius: Theme.radius.pill
                                    color: notifCard.urgency === 2 ? Theme.colors.statusDanger
                                         : (notifCard.urgency === 0 ? Theme.colors.borderSubtle : Theme.colors.accentPrimary)
                                }

                                // Application icon
                                Item {
                                    Layout.alignment: Qt.AlignTop
                                    Layout.topMargin: 2
                                    implicitWidth: 28
                                    implicitHeight: 28

                                    Image {
                                        anchors.fill: parent
                                        visible: notifCard.iconId.length > 0
                                        source: notifCard.iconId.length > 0 ? ("image://theme/" + notifCard.iconId) : ""
                                        sourceSize: Qt.size(28, 28)
                                        fillMode: Image.PreserveAspectFit
                                        smooth: true
                                    }
                                    AetherIcon {
                                        anchors.centerIn: parent
                                        visible: notifCard.iconId.length === 0
                                        name: "notifications"
                                        size: 20
                                        color: Theme.colors.accentPrimary
                                    }
                                }

                                ColumnLayout {
                                    id: notifCol
                                    Layout.fillWidth: true
                                    spacing: 2

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: Theme.spacing.xs
                                        Text {
                                            Layout.fillWidth: true
                                            text: notifCard.modelData.appName || qsTr("Système")
                                            textFormat: Text.PlainText
                                            font.family: Theme.typography.familyUi
                                            font.pixelSize: 11
                                            font.weight: Font.Medium
                                            color: Theme.colors.textSecondary
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: notifCard.modelData.time || ""
                                            font.family: Theme.typography.familyUi
                                            font.pixelSize: 10
                                            color: Theme.colors.textSecondary
                                        }
                                    }

                                    Text {
                                        visible: (notifCard.modelData.summary || "").length > 0
                                        Layout.fillWidth: true
                                        text: notifCard.modelData.summary || ""
                                        textFormat: Text.PlainText
                                        font.family: Theme.typography.familyUi
                                        font.pixelSize: Theme.typography.captionSize
                                        font.weight: Font.DemiBold
                                        color: Theme.colors.textPrimary
                                        wrapMode: Text.Wrap
                                        maximumLineCount: 2
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        visible: (notifCard.modelData.body || "").length > 0
                                        Layout.fillWidth: true
                                        text: notifCard.modelData.body || ""
                                        textFormat: Text.PlainText
                                        font.family: Theme.typography.familyUi
                                        font.pixelSize: 11
                                        color: Theme.colors.textSecondary
                                        wrapMode: Text.Wrap
                                        maximumLineCount: 4
                                        elide: Text.ElideRight
                                    }

                                    Flow {
                                        visible: notifCard.actionItems.length > 0
                                        Layout.fillWidth: true
                                        Layout.topMargin: 4
                                        spacing: Theme.spacing.xs

                                        Repeater {
                                            model: notifCard.actionItems
                                            delegate: AetherButton {
                                                id: actionBtn
                                                required property var modelData
                                                implicitHeight: 24
                                                text: actionBtn.modelData.label
                                                variant: AetherButton.Variant.Secondary
                                                onClicked: trayBackend.invokeNotificationAction(notifCard.modelData.id, actionBtn.modelData.key)
                                            }
                                        }
                                    }
                                }

                                AetherButton {
                                    Layout.alignment: Qt.AlignTop
                                    implicitWidth: 24
                                    implicitHeight: 24
                                    text: "✕"
                                    variant: AetherButton.Variant.Ghost
                                    onClicked: trayBackend.dismissNotification(notifCard.modelData.id)
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing.xs
                        AetherButton {
                            Layout.fillWidth: true; implicitHeight: 32; text: qsTr("Verrouiller")
                            variant: AetherButton.Variant.Secondary
                            onClicked: { AppLauncher.lockSession(); Qt.quit() }
                        }
                        AetherButton {
                            Layout.fillWidth: true; implicitHeight: 32; text: qsTr("Déconnexion")
                            variant: AetherButton.Variant.Danger
                            onClicked: confirmAction.confirm(qsTr("Fermer la session ?"),
                                                            qsTr("Toutes les applications ouvertes seront fermées. Le travail non enregistré sera perdu."),
                                                            function() { AppLauncher.logoutSession(); Qt.quit() })
                        }
                    }
                }

                // Page 3: Réseau & Wi-Fi Submenu
                ColumnLayout {
                    visible: panel.currentPage === 3
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Theme.spacing.sm

                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: netHeadCol.implicitHeight + Theme.spacing.md * 2
                        ColumnLayout {
                            id: netHeadCol
                            anchors.fill: parent
                            spacing: Theme.spacing.xs

                            RowLayout {
                                Layout.fillWidth: true
                                Image {
                                    Layout.preferredWidth: 20; Layout.preferredHeight: 20; sourceSize: Qt.size(20, 20)
                                    source: "image://theme/" + trayBackend.networkIcon
                                    fillMode: Image.PreserveAspectFit
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: trayBackend.networkLabel
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary; elide: Text.ElideRight
                                }
                                AetherButton {
                                    implicitHeight: 26; text: qsTr("Actualiser"); variant: AetherButton.Variant.Ghost
                                    onClicked: { trayBackend.refreshNetwork(); trayBackend.scanWifi() }
                                }
                            }

                            AetherSwitch {
                                text: qsTr("Activer le Wi-Fi")
                                checked: trayBackend.wifiEnabled
                                onToggled: trayBackend.setWifiEnabled(checked)
                            }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 4
                        model: trayBackend.wifiNetworks
                        delegate: AetherCard {
                            id: wifiCard
                            required property var modelData
                            width: ListView.view.width
                            height: 44
                            RowLayout {
                                anchors.fill: parent
                                spacing: Theme.spacing.sm
                                Text {
                                    Layout.fillWidth: true
                                    text: (wifiCard.modelData.active ? "✓ " : "") + wifiCard.modelData.ssid
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                    font.weight: wifiCard.modelData.active ? Font.DemiBold : Font.Normal
                                    color: wifiCard.modelData.active ? Theme.colors.accentPrimary : Theme.colors.textPrimary
                                    elide: Text.ElideRight
                                }
                                Text { text: wifiCard.modelData.signal + "%"; font.family: Theme.typography.familyMono; font.pixelSize: 10; color: Theme.colors.textSecondary }
                                AetherButton {
                                    visible: !wifiCard.modelData.active
                                    implicitHeight: 24; text: qsTr("Connecter"); variant: AetherButton.Variant.Primary
                                    onClicked: trayBackend.connectWifi(wifiCard.modelData.ssid)
                                }
                            }
                        }
                    }

                    AetherButton {
                        Layout.fillWidth: true; implicitHeight: 32; text: qsTr("Paramètres réseau complets ›")
                        variant: AetherButton.Variant.Secondary
                        onClicked: { AppLauncher.launch(["aether-settings"], ["--page=3"]); Qt.quit() }
                    }
                }

                // Page 4: Son — Périphériques de Sortie et d'Entrée (PipeWire)
                ColumnLayout {
                    visible: panel.currentPage === 4
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Theme.spacing.sm

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: qsTr("Périphériques de sortie")
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize; font.weight: Font.DemiBold
                            color: Theme.colors.textSecondary
                        }
                        Item { Layout.fillWidth: true }
                        AetherButton {
                            implicitHeight: 24; text: qsTr("Actualiser"); variant: AetherButton.Variant.Ghost
                            onClicked: trayBackend.refreshAudio()
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 4
                        model: trayBackend.audioSinks
                        delegate: AetherCard {
                            id: sinkCard
                            required property var modelData
                            width: ListView.view.width
                            height: 68
                            elevated: sinkCard.modelData.isDefault

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 4
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: Theme.spacing.xs
                                    MouseArea {
                                        Layout.fillWidth: true
                                        implicitHeight: 22
                                        onClicked: trayBackend.setDefaultAudioDevice(sinkCard.modelData.id)
                                        Text {
                                            anchors.fill: parent
                                            verticalAlignment: Text.AlignVCenter
                                            text: (sinkCard.modelData.isDefault ? "● " : "○ ") + sinkCard.modelData.name
                                            textFormat: Text.PlainText
                                            font.family: Theme.typography.familyUi; font.pixelSize: 11
                                            font.weight: sinkCard.modelData.isDefault ? Font.DemiBold : Font.Normal
                                            color: sinkCard.modelData.isDefault ? Theme.colors.accentPrimary : Theme.colors.textPrimary
                                            elide: Text.ElideRight
                                        }
                                    }
                                    AetherButton {
                                        implicitHeight: 22; text: sinkCard.modelData.muted ? "🔇" : (sinkCard.modelData.volume + "%")
                                        variant: AetherButton.Variant.Ghost
                                        onClicked: trayBackend.toggleDeviceMute(sinkCard.modelData.id)
                                    }
                                }
                                Controls.Slider {
                                    Layout.fillWidth: true
                                    from: 0; to: 100; stepSize: 5
                                    value: Math.min(100, sinkCard.modelData.volume)
                                    onMoved: trayBackend.setDeviceVolume(sinkCard.modelData.id, Math.round(value))
                                }
                            }
                        }
                    }

                    Text {
                        text: qsTr("Périphériques d'entrée (Microphones)")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize; font.weight: Font.DemiBold
                        color: Theme.colors.textSecondary
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 140
                        clip: true
                        spacing: 4
                        model: trayBackend.audioSources
                        delegate: AetherCard {
                            id: srcCard
                            required property var modelData
                            width: ListView.view.width
                            height: 68
                            elevated: srcCard.modelData.isDefault

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 4
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: Theme.spacing.xs
                                    MouseArea {
                                        Layout.fillWidth: true
                                        implicitHeight: 22
                                        onClicked: trayBackend.setDefaultAudioDevice(srcCard.modelData.id)
                                        Text {
                                            anchors.fill: parent
                                            verticalAlignment: Text.AlignVCenter
                                            text: (srcCard.modelData.isDefault ? "● " : "○ ") + srcCard.modelData.name
                                            textFormat: Text.PlainText
                                            font.family: Theme.typography.familyUi; font.pixelSize: 11
                                            font.weight: srcCard.modelData.isDefault ? Font.DemiBold : Font.Normal
                                            color: srcCard.modelData.isDefault ? Theme.colors.accentPrimary : Theme.colors.textPrimary
                                            elide: Text.ElideRight
                                        }
                                    }
                                    AetherButton {
                                        implicitHeight: 22; text: srcCard.modelData.muted ? "🔇" : (srcCard.modelData.volume + "%")
                                        variant: AetherButton.Variant.Ghost
                                        onClicked: trayBackend.toggleDeviceMute(srcCard.modelData.id)
                                    }
                                }
                                Controls.Slider {
                                    Layout.fillWidth: true
                                    from: 0; to: 100; stepSize: 5
                                    value: Math.min(100, srcCard.modelData.volume)
                                    onMoved: trayBackend.setDeviceVolume(srcCard.modelData.id, Math.round(value))
                                }
                            }
                        }
                    }
                }

                // Page 5: Budgie Raven — Calendrier & Lecteur Média MPRIS
                ColumnLayout {
                    visible: panel.currentPage === 5
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Theme.spacing.sm

                    // Monthly Calendar Card
                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: calCol.implicitHeight + Theme.spacing.md * 2
                        ColumnLayout {
                            id: calCol
                            anchors.fill: parent
                            spacing: Theme.spacing.xs

                            RowLayout {
                                Layout.fillWidth: true
                                AetherButton {
                                    implicitWidth: 28; implicitHeight: 24; text: "‹"; variant: AetherButton.Variant.Ghost
                                    onClicked: {
                                        if (panel.calMonth === 0) { panel.calMonth = 11; panel.calYear -= 1 }
                                        else panel.calMonth -= 1
                                    }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: Qt.locale().toString(new Date(panel.calYear, panel.calMonth, 1), "MMMM yyyy")
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary
                                }
                                AetherButton {
                                    implicitWidth: 28; implicitHeight: 24; text: "›"; variant: AetherButton.Variant.Ghost
                                    onClicked: {
                                        if (panel.calMonth === 11) { panel.calMonth = 0; panel.calYear += 1 }
                                        else panel.calMonth += 1
                                    }
                                }
                            }

                            GridLayout {
                                Layout.fillWidth: true
                                columns: 7
                                columnSpacing: 2
                                rowSpacing: 2

                                Repeater {
                                    model: ["L", "M", "M", "J", "V", "S", "D"]
                                    delegate: Text {
                                        required property string modelData
                                        Layout.fillWidth: true
                                        horizontalAlignment: Text.AlignHCenter
                                        text: modelData
                                        font.family: Theme.typography.familyUi; font.pixelSize: 10; font.weight: Font.Bold
                                        color: Theme.colors.textSecondary
                                    }
                                }

                                Repeater {
                                    model: panel.monthDaysModel(panel.calYear, panel.calMonth)
                                    delegate: Rectangle {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        implicitHeight: 24
                                        radius: Theme.radius.sm
                                        color: modelData.isToday ? Theme.colors.accentPrimary : "transparent"
                                        Text {
                                            anchors.centerIn: parent
                                            visible: modelData.day > 0
                                            text: modelData.day > 0 ? modelData.day.toString() : ""
                                            font.family: Theme.typography.familyUi; font.pixelSize: 11
                                            font.weight: modelData.isToday ? Font.Bold : Font.Normal
                                            color: modelData.isToday ? Theme.colors.textOnAccent : Theme.colors.textPrimary
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // MPRIS Media Player Card (Budgie Raven style)
                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: mediaCol.implicitHeight + Theme.spacing.md * 2
                        elevated: true
                        ColumnLayout {
                            id: mediaCol
                            anchors.fill: parent
                            spacing: Theme.spacing.xs

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    Layout.fillWidth: true
                                    text: trayBackend.mediaAvailable ? ("🎵 " + trayBackend.mediaPlayer) : qsTr("🎵 Lecteur média")
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize; font.weight: Font.Bold
                                    color: Theme.colors.textSecondary; elide: Text.ElideRight
                                }
                                AetherButton {
                                    implicitHeight: 22; text: qsTr("Actualiser"); variant: AetherButton.Variant.Ghost
                                    onClicked: trayBackend.refreshMedia()
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: trayBackend.mediaAvailable ? trayBackend.mediaTitle : qsTr("Aucune lecture en cours")
                                textFormat: Text.PlainText
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                color: Theme.colors.textPrimary; elide: Text.ElideRight
                            }

                            Text {
                                visible: trayBackend.mediaAvailable && trayBackend.mediaArtist.length > 0
                                Layout.fillWidth: true
                                text: trayBackend.mediaArtist
                                textFormat: Text.PlainText
                                font.family: Theme.typography.familyUi; font.pixelSize: 11
                                color: Theme.colors.textSecondary; elide: Text.ElideRight
                            }

                            RowLayout {
                                visible: trayBackend.mediaAvailable
                                Layout.alignment: Qt.AlignHCenter
                                spacing: Theme.spacing.sm
                                AetherButton { implicitWidth: 36; implicitHeight: 28; text: "⏮"; variant: AetherButton.Variant.Secondary; onClicked: trayBackend.mediaPrevious() }
                                AetherButton { implicitWidth: 44; implicitHeight: 28; text: trayBackend.mediaPlaying ? "⏸" : "▶"; variant: AetherButton.Variant.Primary; onClicked: trayBackend.mediaPlayPause() }
                                AetherButton { implicitWidth: 36; implicitHeight: 28; text: "⏭"; variant: AetherButton.Variant.Secondary; onClicked: trayBackend.mediaNext() }
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                }

                // Page 6: Bluetooth Submenu
                ColumnLayout {
                    visible: panel.currentPage === 6
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Theme.spacing.sm

                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: btHeadCol.implicitHeight + Theme.spacing.md * 2
                        ColumnLayout {
                            id: btHeadCol
                            anchors.fill: parent
                            spacing: Theme.spacing.xs

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "ᛒ"
                                    font.pixelSize: 18
                                    font.weight: Font.Bold
                                    color: trayBackend.bluetoothEnabled ? Theme.colors.accentPrimary : Theme.colors.textSecondary
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: !trayBackend.bluetoothAvailable
                                        ? qsTr("Aucun adaptateur Bluetooth")
                                        : (trayBackend.bluetoothEnabled ? qsTr("Bluetooth activé") : qsTr("Bluetooth désactivé"))
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary; elide: Text.ElideRight
                                }
                                AetherButton {
                                    visible: trayBackend.bluetoothAvailable && trayBackend.bluetoothEnabled
                                    implicitHeight: 26
                                    text: trayBackend.bluetoothScanning ? qsTr("Recherche…") : qsTr("Rechercher")
                                    variant: AetherButton.Variant.Ghost
                                    onClicked: trayBackend.scanBluetooth()
                                }
                            }

                            AetherSwitch {
                                visible: trayBackend.bluetoothAvailable
                                text: qsTr("Activer le Bluetooth")
                                checked: trayBackend.bluetoothEnabled
                                onToggled: trayBackend.setBluetoothEnabled(checked)
                            }
                        }
                    }

                    Text {
                        visible: trayBackend.bluetoothAvailable && trayBackend.bluetoothEnabled && trayBackend.bluetoothDevices.length === 0
                        Layout.fillWidth: true
                        Layout.topMargin: Theme.spacing.md
                        horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Aucun appareil Bluetooth détecté")
                        font.family: Theme.typography.familyUi
                        font.pixelSize: Theme.typography.captionSize
                        color: Theme.colors.textSecondary
                    }

                    ListView {
                        visible: trayBackend.bluetoothAvailable && trayBackend.bluetoothEnabled && trayBackend.bluetoothDevices.length > 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 4
                        model: trayBackend.bluetoothDevices
                        delegate: AetherCard {
                            id: btCard
                            required property var modelData
                            width: ListView.view.width
                            height: 48
                            elevated: btCard.modelData.connected
                            RowLayout {
                                anchors.fill: parent
                                spacing: Theme.spacing.sm
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        Layout.fillWidth: true
                                        text: btCard.modelData.name
                                        textFormat: Text.PlainText
                                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                        font.weight: btCard.modelData.connected ? Font.Bold : Font.Normal
                                        color: btCard.modelData.connected ? Theme.colors.accentPrimary : Theme.colors.textPrimary
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: btCard.modelData.connected ? qsTr("Connecté") : btCard.modelData.mac
                                        font.family: Theme.typography.familyUi; font.pixelSize: 10
                                        color: Theme.colors.textSecondary
                                    }
                                }
                                AetherButton {
                                    implicitHeight: 26
                                    text: btCard.modelData.connected ? qsTr("Déconnecter") : qsTr("Connecter")
                                    variant: btCard.modelData.connected ? AetherButton.Variant.Secondary : AetherButton.Variant.Primary
                                    onClicked: trayBackend.toggleBluetoothDevice(btCard.modelData.mac, btCard.modelData.connected)
                                }
                            }
                        }
                    }

                    Item {
                        Layout.fillHeight: true
                        visible: !trayBackend.bluetoothAvailable || !trayBackend.bluetoothEnabled || trayBackend.bluetoothDevices.length === 0
                    }
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.colors.glassBorder }

                // Bottom Quick Sliders (Global Volume & Transparence)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing.xs

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing.sm
                        Text { text: "🔈"; font.pixelSize: 13; color: Theme.colors.textSecondary }
                        Controls.Slider {
                            Layout.fillWidth: true
                            from: 0; to: 100; stepSize: 5
                            value: trayBackend.defaultVolume
                            onMoved: AppLauncher.launch(["wpctl"], ["set-volume", "@DEFAULT_AUDIO_SINK@", (Math.round(value) / 100.0).toFixed(2)])
                        }
                        Text { text: "🔊"; font.pixelSize: 13; color: Theme.colors.textPrimary }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing.sm
                        Text { text: "◐"; font.pixelSize: 13; color: Theme.colors.textSecondary }
                        Controls.Slider {
                            Layout.fillWidth: true
                            from: 0.12; to: 0.95
                            value: Theme.glassOpacity
                            onMoved: Theme.glassOpacity = value
                        }
                        Text { text: "☀"; font.pixelSize: 13; color: Theme.colors.textPrimary }
                    }
                }
            }
        }
    }
}
