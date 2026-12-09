pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Effects
import QtQuick.Layouts
import Aether.DesignSystem
import Aether.Components

Window {
    id: dock

    component TrayIcon : Item {
        id: trayRoot
        required property string iconName
        property color tintColor: Theme.colors.textPrimary
        property int iconSize: 18

        implicitWidth: iconSize
        implicitHeight: iconSize

        Image {
            id: rawSvg
            anchors.fill: parent
            sourceSize: Qt.size(trayRoot.iconSize * 2, trayRoot.iconSize * 2)
            source: "image://theme/" + trayRoot.iconName
            fillMode: Image.PreserveAspectFit
            smooth: true
            visible: false
        }

        MultiEffect {
            source: rawSvg
            anchors.fill: rawSvg
            colorization: 1.0
            colorizationColor: trayRoot.tintColor
        }
    }

    property var previewWindows: []
    property Item previewAnchor: null
    property bool previewIconHovered: false

    function requestPreview(anchor, windowsList) {
        previewCloseTimer.stop()
        if (!windowsList || windowsList.length === 0) {
            previewOpenTimer.stop()
            previewWin.visible = false
            return
        }
        dock.previewAnchor = anchor
        dock.previewWindows = windowsList
        dock.previewIconHovered = true
        previewOpenTimer.restart()
    }

    function cancelPreview() {
        dock.previewIconHovered = false
        previewOpenTimer.stop()
        previewCloseTimer.restart()
    }

    function hidePreviewNow() {
        dock.previewIconHovered = false
        previewOpenTimer.stop()
        previewCloseTimer.stop()
        previewWin.visible = false
    }

    Timer {
        id: previewOpenTimer
        interval: 180
        onTriggered: {
            if (!dock.previewIconHovered || !dock.previewAnchor || dock.previewWindows.length === 0) return
            previewWin.thumbRev++
            var pt = dock.previewAnchor.mapToItem(dock.contentItem, dock.previewAnchor.width / 2, 0)
            var popW = Math.max(220, previewWin.contentWidth)
            controller.positionPreviewWindow(previewWin, Math.round(pt.x), popW, 10, controller.position === "top")
            previewWin.visible = true
        }
    }

    Timer {
        id: previewCloseTimer
        interval: 160
        onTriggered: {
            if (!dock.previewIconHovered && !previewWin.hovered) {
                previewWin.visible = false
            }
        }
    }

    Window {
        id: previewWin
        screen: dock.screen
        flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
        color: "transparent"
        visible: false
        width: Math.max(220, previewCardsRow.implicitWidth + 16)
        height: 162

        property int thumbRev: 0
        readonly property int contentWidth: previewCardsRow.implicitWidth + 16
        readonly property bool hovered: previewHover.hovered

        AetherGlassSurface {
            anchors.fill: parent
            cornerRadius: Theme.radius.md

            glassContent: Item {
                anchors.fill: parent

                HoverHandler {
                    id: previewHover
                    onHoveredChanged: {
                        if (hovered) previewCloseTimer.stop()
                        else previewCloseTimer.restart()
                    }
                }

                RowLayout {
                    id: previewCardsRow
                    anchors.centerIn: parent
                    spacing: Theme.spacing.sm

                    Repeater {
                        model: dock.previewWindows
                        delegate: Rectangle {
                            id: wCard
                            required property var modelData
                            implicitWidth: 204
                            implicitHeight: 146
                            radius: Theme.radius.sm
                            color: wCardMouse.containsMouse
                                ? Theme.colors.bgHover
                                : (wCard.modelData.isActive
                                    ? Qt.rgba(Theme.colors.accentPrimary.r, Theme.colors.accentPrimary.g, Theme.colors.accentPrimary.b, 0.22)
                                    : Qt.rgba(1, 1, 1, 0.06))
                            border.width: 1
                            border.color: (wCardMouse.containsMouse || wCard.modelData.isActive)
                                ? Theme.colors.accentPrimary
                                : Theme.colors.glassBorder

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 6
                                spacing: 5

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 5
                                    Image {
                                        Layout.preferredWidth: 14; Layout.preferredHeight: 14
                                        sourceSize: Qt.size(16, 16)
                                        source: "image://theme/" + wCard.modelData.iconName
                                        fillMode: Image.PreserveAspectFit; smooth: true
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: wCard.modelData.title
                                        textFormat: Text.PlainText
                                        font.family: Theme.typography.familyUi; font.pixelSize: 11
                                        font.weight: wCard.modelData.isActive ? Font.DemiBold : Font.Normal
                                        color: Theme.colors.textPrimary; elide: Text.ElideRight
                                    }
                                    Rectangle {
                                        implicitWidth: 18; implicitHeight: 18; radius: Theme.radius.xs
                                        color: wCloseMouse.containsMouse ? Theme.colors.statusDanger : "transparent"
                                        Text {
                                            anchors.centerIn: parent; text: "✕"; font.pixelSize: 9
                                            color: wCloseMouse.containsMouse ? Theme.colors.textOnAccent : Theme.colors.textSecondary
                                        }
                                        MouseArea {
                                            id: wCloseMouse
                                            anchors.fill: parent; hoverEnabled: true
                                            onClicked: {
                                                var idx = wCard.modelData.windowIndex
                                                Qt.callLater(function() { windowTracker.closeWindow(idx) })
                                                if (dock.previewWindows.length <= 1) dock.hidePreviewNow()
                                            }
                                        }
                                    }
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: Theme.radius.xs
                                    color: Qt.rgba(0, 0, 0, 0.35)
                                    clip: true

                                    Image {
                                        id: tImg
                                        anchors.fill: parent; anchors.margins: 2
                                        asynchronous: true; cache: false
                                        fillMode: Image.PreserveAspectFit; smooth: true
                                        source: (previewWin.visible && wCard.modelData.uuid)
                                            ? ("image://winthumb/" + encodeURIComponent(wCard.modelData.uuid) + "?r=" + previewWin.thumbRev)
                                            : ""
                                    }

                                    Image {
                                        visible: tImg.status !== Image.Ready
                                        anchors.centerIn: parent
                                        width: 36; height: 36; sourceSize: Qt.size(48, 48)
                                        source: "image://theme/" + wCard.modelData.iconName
                                        fillMode: Image.PreserveAspectFit; opacity: 0.8
                                    }
                                }
                            }

                            MouseArea {
                                id: wCardMouse
                                anchors.fill: parent; anchors.topMargin: 24; hoverEnabled: true
                                onClicked: {
                                    windowTracker.activateWindow(wCard.modelData.windowIndex)
                                    dock.hidePreviewNow()
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    flags: Qt.FramelessWindowHint
    color: "transparent"

    property int windowRevision: 0
    property var unpinnedOpenList: []
    property string timeString: ""
    property string dateString: ""
    property bool trayExpanded: true
    property bool wifiEnabled: true
    property bool muted: false
    property int volumePercent: 75

    WindowTrackerModel {
        id: windowTracker
        onWindowsUpdated: {
            dock.windowRevision++
            dock.unpinnedOpenList = windowTracker.unpinnedWindows(AetherSettings.pinnedApps)
        }
    }

    SystemTrayBackend {
        id: trayBackend
        Component.onCompleted: startNotificationServer()
    }

    Timer {
        interval: 5000
        running: true
        repeat: true
        onTriggered: trayBackend.refreshNetwork()
    }

    Connections {
        target: AetherSettings
        function onPinnedAppsChanged() {
            dock.windowRevision++
            dock.unpinnedOpenList = windowTracker.unpinnedWindows(AetherSettings.pinnedApps)
        }
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            var now = new Date()
            // The session's own formats (24 h or AM/PM, order of the date), not a fixed French layout.
            var loc = Qt.locale()
            dock.timeString = loc.toString(now, loc.timeFormat(Locale.ShortFormat))
            dock.dateString = loc.toString(now, loc.dateFormat(Locale.ShortFormat))
        }
    }
    // --pill and --distro-logo only choose the state the dock starts in. The first change made in the
    // settings takes over, on every screen: otherwise a dock started with a flag ignored the settings
    // window for the whole session.
    property bool pillFlagActive: typeof initialFullWidth !== "undefined" && !initialFullWidth
    property bool logoFlagActive: typeof initialUseDistroLogo !== "undefined" && initialUseDistroLogo

    Connections {
        target: AetherSettings
        function onDockFullWidthChanged() { dock.pillFlagActive = false }
        function onUseDistroLogoChanged() { dock.logoFlagActive = false }
    }


    DockController {
        id: controller
        targetWindow: dock
        fullWidth: dock.pillFlagActive ? false : AetherSettings.dockFullWidth
        centered: AetherSettings.dockCentered
        reserveSpace: typeof initialReserveSpace !== "undefined" ? initialReserveSpace : false
        useDistroLogo: dock.logoFlagActive ? true : AetherSettings.useDistroLogo
        barHeight: AetherSettings.dockHeight
        sideMargin: AetherSettings.dockSideMargin
        position: AetherSettings.dockPosition
        pillWidth: pillContent.implicitWidth + Theme.spacing.xl * 2
    }

    GlassBlur {
        targetWindow: dock
        enabled: Theme.windowEffectEnabled && !Theme.isHighContrast
        cornerRadius: controller.fullWidth ? AetherSettings.dockCornerRadius : Math.round(dock.height / 2)
    }

    AetherGlassSurface {
        anchors.fill: parent
        cornerRadius: controller.fullWidth ? AetherSettings.dockCornerRadius : Math.round(dock.height / 2)

        glassContent: Item {
            anchors.fill: parent

            // 1. Far-Left Start & Activity Controls (Full-Width Taskbar mode)
            RowLayout {
                id: leftActions
                visible: controller.fullWidth
                anchors.left: parent.left
                anchors.leftMargin: Theme.spacing.md
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.spacing.xs

                // Start / Applications Menu button
                Rectangle {
                    implicitWidth: 40
                    implicitHeight: 40
                    radius: Theme.radius.pill
                    color: leftStartMouse.containsMouse
                        ? Qt.alpha(Theme.colors.accentPrimary, 0.42)
                        : Qt.alpha(Theme.colors.accentPrimary, 0.24)
                    border.width: 1
                    border.color: leftStartMouse.containsMouse ? Theme.colors.accentHover : Theme.colors.glassBorder
                    scale: leftStartMouse.containsMouse ? 1.08 : 1.0

                    Behavior on scale {
                        NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                    }
                    Behavior on color {
                        ColorAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                    }

                    Image {
                        anchors.centerIn: parent
                        width: 24
                        height: 24
                        sourceSize: Qt.size(24, 24)
                        source: controller.resolvedStartLogo
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    MouseArea {
                        id: leftStartMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onPressed: controller.notePointerPress()
                        onClicked: controller.openLauncher()
                    }
                    Controls.ToolTip {
                        visible: leftStartMouse.containsMouse
                        text: qsTr("Menu Démarrer Aether (Super)")
                        delay: 250
                        popupType: Controls.Popup.Window
                    }
                }

                // Activity / Multitasking View button (overlapping cards icon)
                Rectangle {
                    implicitWidth: 38
                    implicitHeight: 38
                    radius: Theme.radius.sm
                    color: activityMouse.containsMouse ? Theme.colors.bgHover : "transparent"
                    border.width: activityMouse.containsMouse ? 1 : 0
                    border.color: Theme.colors.glassBorder

                    Item {
                        anchors.centerIn: parent
                        width: 18
                        height: 14
                        Rectangle {
                            x: 0; y: 3; width: 12; height: 10; radius: 2
                            color: "transparent"
                            border.width: 1.5
                            border.color: Theme.colors.textPrimary
                        }
                        Rectangle {
                            x: 5; y: 0; width: 12; height: 10; radius: 2
                            color: Theme.colors.bgElevated
                            border.width: 1.5
                            border.color: Theme.colors.accentPrimary
                        }
                    }

                    MouseArea {
                        id: activityMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        onClicked: function(mouse) {
                            if (mouse.button === Qt.RightButton) {
                                controller.showAllWindows()
                            } else {
                                controller.toggleOverview()
                            }
                        }
                        onWheel: function(wheel) {
                            if (wheel.angleDelta.y > 0) {
                                controller.previousDesktop()
                            } else {
                                controller.nextDesktop()
                            }
                        }
                    }
                    Controls.ToolTip {
                        visible: activityMouse.containsMouse
                        text: qsTr("Vue d'ensemble des fenêtres (clic droit : tous les bureaux, molette : changer de bureau)")
                        delay: 250
                        popupType: Controls.Popup.Window
                    }
                }

                // Snap Layouts button (2, 3, 4 windows)
                Rectangle {
                    implicitWidth: 36
                    implicitHeight: 36
                    radius: Theme.radius.sm
                    color: snapBtnMouse.containsMouse ? Theme.colors.bgHover : "transparent"
                    border.width: snapBtnMouse.containsMouse ? 1 : 0
                    border.color: Theme.colors.glassBorder

                    Grid {
                        anchors.centerIn: parent
                        columns: 2
                        spacing: 2
                        Repeater {
                            model: 4
                            Rectangle {
                                width: 6
                                height: 6
                                radius: 1.5
                                color: Theme.colors.textPrimary
                            }
                        }
                    }

                    MouseArea {
                        id: snapBtnMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onPressed: controller.notePointerPress()
                        onClicked: controller.openSnapLayouts()
                    }
                    Controls.ToolTip {
                        visible: snapBtnMouse.containsMouse
                        text: qsTr("Dispositions des fenêtres (Super+Z)")
                        delay: 250
                        popupType: Controls.Popup.Window
                    }
                }
            }

            // 2. Main Apps Row (centered in FullWidth+Centered or Pill, or after leftActions when Left-aligned)
            RowLayout {
                id: pillContent
                anchors.verticalCenter: parent.verticalCenter
                // Placed by x and width, never by two competing horizontal anchors: with left and
                // horizontalCenter set at once while the mode switched, the anchors fixed a width that
                // stayed after they were removed, and the layout then spread the icons over the whole bar.
                readonly property bool centerInBar: !controller.fullWidth || controller.centered
                width: implicitWidth
                x: centerInBar ? Math.round((parent.width - width) / 2)
                               : leftActions.x + leftActions.width + Theme.spacing.md
                spacing: Theme.spacing.xs

                // Start + Separator only shown inside pill when in Floating Pill mode
                RowLayout {
                    visible: !controller.fullWidth
                    spacing: Theme.spacing.xs

                    Rectangle {
                        implicitWidth: 40
                        implicitHeight: 40
                        radius: Theme.radius.pill
                        color: pillStartMouse.containsMouse
                            ? Qt.alpha(Theme.colors.accentPrimary, 0.42)
                            : Qt.alpha(Theme.colors.accentPrimary, 0.24)
                        border.width: 1
                        border.color: pillStartMouse.containsMouse ? Theme.colors.accentHover : Theme.colors.glassBorder
                        scale: pillStartMouse.containsMouse ? 1.08 : 1.0

                        Behavior on scale {
                            NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                        }

                        Grid {
                            anchors.centerIn: parent
                            columns: 2
                            spacing: 3
                            Repeater {
                                model: 4
                                Rectangle {
                                    required property int index
                                    width: 6
                                    height: 6
                                    radius: 2
                                    color: index === 0 ? Theme.colors.accentHover : Theme.colors.textPrimary
                                }
                            }
                        }

                        MouseArea {
                            id: pillStartMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onPressed: controller.notePointerPress()
                            onClicked: controller.openLauncher()
                        }
                    }

                    Rectangle {
                        implicitWidth: 1
                        implicitHeight: 24
                        color: Theme.colors.glassBorder
                    }
                }

                // 3. Pinned & Running Apps (Dynamic from AetherSettings.pinnedApps)
                Repeater {
                    model: AetherSettings.pinnedApps

                    delegate: Rectangle {
                        id: dockItem
                        required property var modelData
                        required property int index

                        readonly property int iconPx: Math.max(24, Math.min(46, Math.round(dock.height * 0.60)))
                        implicitWidth: iconPx + 10
                        implicitHeight: dock.height - 8
                        radius: Theme.radius.sm

                        readonly property var openWindows: (dock.windowRevision >= 0)
                            ? windowTracker.windowsForApp(dockItem.modelData.id, dockItem.modelData.cmds)
                            : []
                        readonly property bool isRunning: dockItem.openWindows.length > 0
                        readonly property bool isFocused: dockItem.openWindows.some(function(w) { return w.isActive })
                        readonly property bool needsAttention: dockItem.openWindows.some(function(w) { return w.demandsAttention })
                        readonly property bool isHovered: itemMouse.containsMouse

                        // Only show subtle hover background (no permanent square around open apps)
                        color: isHovered ? Theme.colors.bgHover : "transparent"

                        Behavior on color {
                            ColorAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                        }

                        Accessible.role: Accessible.Button
                        Accessible.name: dockItem.modelData.label

                        Image {
                            id: iconTile
                            width: dockItem.iconPx
                            height: dockItem.iconPx
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.verticalCenter: parent.verticalCenter
                            sourceSize: Qt.size(48, 48)
                            source: "image://theme/" + dockItem.modelData.icon
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            scale: dockItem.isHovered ? 1.15 : 1.0
                            transformOrigin: Item.Bottom

                            Behavior on scale {
                                NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                            }
                        }

                        // Running indicator, shared with the unpinned entries: accent when focused,
                        // warning when a window asks for attention, wider when several windows are open.
                        Rectangle {
                            visible: dockItem.isRunning
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 2
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: (dockItem.isFocused ? 18 : 10) + (dockItem.openWindows.length > 1 ? 6 : 0)
                            height: 3
                            radius: Theme.radius.pill
                            color: dockItem.needsAttention ? Theme.colors.statusWarning
                                 : (dockItem.isFocused ? Theme.colors.accentPrimary : Theme.colors.textPrimary)
                            opacity: (dockItem.isFocused || dockItem.needsAttention) ? 1.0 : 0.65
                            Behavior on width { NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic } }
                        }

                        // Notification count badge (Unity LauncherEntry / D-Bus Notifications)
                        Rectangle {
                            readonly property int count: (trayBackend.badgeRevision >= 0 && trayBackend.notificationCount >= 0)
                                ? trayBackend.badgeCountForApp(dockItem.modelData.id, dockItem.modelData.label, dockItem.modelData.cmds)
                                : 0
                            visible: count > 0
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.topMargin: 2
                            anchors.rightMargin: 2
                            implicitWidth: Math.max(16, pinnedBadgeTxt.implicitWidth + 6)
                            implicitHeight: 16
                            radius: Theme.radius.pill
                            color: Theme.colors.statusDanger
                            border.width: 1
                            border.color: Qt.rgba(0, 0, 0, 0.35)
                            Text {
                                id: pinnedBadgeTxt
                                anchors.centerIn: parent
                                text: parent.count > 99 ? "99+" : parent.count.toString()
                                font.family: Theme.typography.familyUi
                                font.pixelSize: 9
                                font.weight: Font.Bold
                                color: Theme.colors.textOnAccent
                            }
                        }

                        MouseArea {
                            id: itemMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                            onEntered: if (!itemMenu.visible) dock.requestPreview(dockItem, dockItem.openWindows)
                            onExited: dock.cancelPreview()
                            onClicked: function(mouse) {
                                dock.hidePreviewNow()
                                if (mouse.button === Qt.RightButton) {
                                    itemMenu.popup()
                                } else if (mouse.button === Qt.MiddleButton) {
                                    AppLauncher.launchDesktopApp(dockItem.modelData.id, dockItem.modelData.cmds)
                                } else {
                                    if (!windowTracker.activateAppWindow(dockItem.modelData.id, dockItem.modelData.cmds)) {
                                        AppLauncher.launchDesktopApp(dockItem.modelData.id, dockItem.modelData.cmds)
                                    }
                                }
                            }
                        }

                        Controls.Menu {
                            id: itemMenu
                            popupType: Controls.Popup.Window

                            Controls.MenuItem {
                                text: qsTr("Ouvrir")
                                onTriggered: AppLauncher.launchDesktopApp(dockItem.modelData.id, dockItem.modelData.cmds)
                            }
                            Controls.MenuItem {
                                text: qsTr("Déplacer à gauche")
                                enabled: dockItem.index > 0
                                onTriggered: {
                                    var i = dockItem.index
                                    Qt.callLater(function() { AetherSettings.movePinnedApp(i, i - 1) })
                                }
                            }
                            Controls.MenuItem {
                                text: qsTr("Déplacer à droite")
                                enabled: dockItem.index < AetherSettings.pinnedApps.length - 1
                                onTriggered: {
                                    var i = dockItem.index
                                    Qt.callLater(function() { AetherSettings.movePinnedApp(i, i + 1) })
                                }
                            }
                            Controls.MenuItem {
                                text: qsTr("Désépingler de la barre")
                                onTriggered: {
                                    var appId = dockItem.modelData.id
                                    Qt.callLater(function() { AetherSettings.unpinApp(appId) })
                                }
                            }
                        }

                        Controls.ToolTip {
                            visible: itemMouse.containsMouse && !itemMenu.visible && dockItem.openWindows.length === 0
                            text: dockItem.modelData.label
                            delay: 200
                            popupType: Controls.Popup.Window
                            contentItem: Text {
                                text: dockItem.modelData.label
                                textFormat: Text.PlainText // content from other programs: never rich text
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.captionSize
                                color: Theme.colors.textPrimary
                            }
                        }
                    }
                }

                // 3b. Unpinned Open Windows (Zen Browser, Steam, etc. detected via Wayland)
                Rectangle {
                    visible: dock.unpinnedOpenList.length > 0
                    implicitWidth: 1
                    implicitHeight: 24
                    color: Theme.colors.glassBorder
                }

                Repeater {
                    model: dock.unpinnedOpenList

                    delegate: Rectangle {
                        id: openWinItem
                        required property var modelData

                        readonly property int iconPx: Math.max(24, Math.min(46, Math.round(dock.height * 0.60)))
                        implicitWidth: iconPx + 10
                        implicitHeight: dock.height - 8
                        radius: Theme.radius.sm
                        color: openWinMouse.containsMouse ? Theme.colors.bgHover : "transparent"

                        Accessible.role: Accessible.Button
                        Accessible.name: openWinItem.modelData.appName

                        Image {
                            width: openWinItem.iconPx
                            height: openWinItem.iconPx
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.verticalCenter: parent.verticalCenter
                            sourceSize: Qt.size(48, 48)
                            source: "image://theme/" + openWinItem.modelData.iconName
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            scale: openWinMouse.containsMouse ? 1.15 : 1.0
                            transformOrigin: Item.Bottom

                            Behavior on scale {
                                NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                            }
                        }

                        // Notification count badge (Unity LauncherEntry / D-Bus Notifications)
                        Rectangle {
                            readonly property int count: (trayBackend.badgeRevision >= 0 && trayBackend.notificationCount >= 0)
                                ? trayBackend.badgeCountForApp(openWinItem.modelData.appId, openWinItem.modelData.title, [openWinItem.modelData.appId])
                                : 0
                            visible: count > 0
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.topMargin: 2
                            anchors.rightMargin: 2
                            implicitWidth: Math.max(16, openBadgeTxt.implicitWidth + 6)
                            implicitHeight: 16
                            radius: Theme.radius.pill
                            color: Theme.colors.statusDanger
                            border.width: 1
                            border.color: Qt.rgba(0, 0, 0, 0.35)
                            Text {
                                id: openBadgeTxt
                                anchors.centerIn: parent
                                text: parent.count > 99 ? "99+" : parent.count.toString()
                                font.family: Theme.typography.familyUi
                                font.pixelSize: 9
                                font.weight: Font.Bold
                                color: Theme.colors.textOnAccent
                            }
                        }

                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 2
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: (openWinItem.modelData.isActive ? 18 : 10) + (openWinItem.modelData.windowCount > 1 ? 6 : 0)
                            height: 3
                            radius: Theme.radius.pill
                            color: openWinItem.modelData.demandsAttention ? Theme.colors.statusWarning
                                 : (openWinItem.modelData.isActive ? Theme.colors.accentPrimary : Theme.colors.textPrimary)
                            opacity: (openWinItem.modelData.isActive || openWinItem.modelData.demandsAttention) ? 1.0 : 0.65
                            Behavior on width { NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic } }
                        }

                        MouseArea {
                            id: openWinMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            onEntered: {
                                if (!openWinMenu.visible) {
                                    var list = windowTracker.windowsForApp(openWinItem.modelData.appId, [openWinItem.modelData.appId])
                                    dock.requestPreview(openWinItem, list.length > 0 ? list : [openWinItem.modelData])
                                }
                            }
                            onExited: dock.cancelPreview()
                            onClicked: function(mouse) {
                                dock.hidePreviewNow()
                                if (mouse.button === Qt.RightButton) {
                                    openWinMenu.popup()
                                } else {
                                    openWinItem.toggle()
                                }
                            }
                        }

                        Controls.Menu {
                            id: openWinMenu
                            popupType: Controls.Popup.Window
                            Controls.MenuItem {
                                text: qsTr("Afficher / Réduire")
                                onTriggered: openWinItem.toggle()
                            }
                            Controls.MenuItem {
                                text: qsTr("Épingler à la barre des tâches")
                                enabled: openWinItem.modelData.appId.length > 0
                                onTriggered: {
                                    var appId = openWinItem.modelData.appId
                                    var label = openWinItem.modelData.appName.length > 0 ? openWinItem.modelData.appName : appId
                                    var icon = openWinItem.modelData.iconName
                                    Qt.callLater(function() {
                                        AetherSettings.pinApp(appId, label, icon, [appId])
                                    })
                                }
                            }
                            Controls.MenuItem {
                                text: qsTr("Fermer")
                                onTriggered: {
                                    var winIdx = openWinItem.modelData.windowIndex
                                    Qt.callLater(function() { windowTracker.closeWindow(winIdx) })
                                }
                            }
                        }

                        // Grouped entry: a click minimizes the focused window of the application,
                        // or brings back the one seen last. Windows without an application id stay single.
                        function toggle() {
                            if (openWinItem.modelData.appId.length > 0) {
                                windowTracker.activateAppWindow(openWinItem.modelData.appId, [openWinItem.modelData.appId])
                            } else {
                                windowTracker.activateOrMinimize(openWinItem.modelData.windowIndex)
                            }
                        }
                    }
                }

                // Compact controls when in Floating Pill mode
                RowLayout {
                    visible: !controller.fullWidth
                    spacing: Theme.spacing.xs

                    Rectangle {
                        implicitWidth: 1
                        implicitHeight: 24
                        color: Theme.colors.glassBorder
                    }

                    // Notifications: same entry and badge as the full bar.
                    Rectangle {
                        implicitWidth: pillNotifRow.implicitWidth + Theme.spacing.sm * 2
                        implicitHeight: 32
                        radius: Theme.radius.sm
                        color: pillNotifMouse.containsMouse ? Theme.colors.bgHover : "transparent"
                        Accessible.role: Accessible.Button
                        Accessible.name: qsTr("Notifications")

                        RowLayout {
                            id: pillNotifRow
                            anchors.centerIn: parent
                            spacing: 5
                            TrayIcon {
                                iconName: trayBackend.doNotDisturb ? "notifications-disabled-symbolic" : "notifications-symbolic"
                                iconSize: 16
                                tintColor: trayBackend.doNotDisturb ? Theme.colors.textSecondary : Theme.colors.textPrimary
                            }
                            Rectangle {
                                visible: trayBackend.notificationCount > 0
                                implicitWidth: 16
                                implicitHeight: 16
                                radius: Theme.radius.pill
                                color: Theme.colors.accentPrimary
                                Text {
                                    anchors.centerIn: parent
                                    text: trayBackend.notificationCount > 99 ? "99+" : trayBackend.notificationCount.toString()
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: 9
                                    font.weight: Font.Bold
                                    color: Theme.colors.textOnAccent
                                }
                            }
                        }

                        MouseArea {
                            id: pillNotifMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onPressed: controller.notePointerPress()
                            onClicked: controller.openControlPanelPage(2)
                        }
                    }

                    // Time only: the pill is narrow; the date is one click away in the calendar page.
                    MouseArea {
                        // Padding on the left only: the pill already adds its own on the right, and an extra
                        // one made the content sit 8 px further from the right edge than from the left.
                        implicitWidth: pillClock.implicitWidth + Theme.spacing.sm
                        implicitHeight: 32
                        hoverEnabled: true
                        Accessible.role: Accessible.Button
                        Accessible.name: dock.timeString + " " + dock.dateString
                        onPressed: controller.notePointerPress()
                        onClicked: controller.openControlPanelPage(5)

                        Text {
                            id: pillClock
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            text: dock.timeString
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.captionSize
                            font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                    }
                }
            }

            // 4. Right UKUI + Deepin System Tray & Controls (Full-Width Taskbar mode)
            RowLayout {
                id: rightTray
                visible: controller.fullWidth
                anchors.right: parent.right
                anchors.rightMargin: Theme.spacing.sm
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.spacing.xs

                // Background / Minimized Apps Tray (StatusNotifierItem: Steam, ChatGPT, Vesktop, etc.)
                Rectangle {
                    visible: trayBackend.trayItems.length > 0
                    implicitWidth: sniRow.implicitWidth + Theme.spacing.sm * 2
                    implicitHeight: 34
                    radius: Theme.radius.sm
                    color: Qt.rgba(1, 1, 1, 0.07)
                    border.width: 1
                    border.color: Theme.colors.glassBorder

                    RowLayout {
                        id: sniRow
                        anchors.centerIn: parent
                        spacing: 4

                        Repeater {
                            model: trayBackend.trayItems
                            delegate: Rectangle {
                                id: sniItem
                                required property var modelData
                                implicitWidth: 26
                                implicitHeight: 26
                                radius: Theme.radius.xs
                                color: sniMouse.containsMouse ? Theme.colors.bgHover : "transparent"

                                Image {
                                    anchors.centerIn: parent
                                    width: 18
                                    height: 18
                                    sourceSize: Qt.size(32, 32)
                                    source: sniItem.modelData.iconSource
                                    fillMode: Image.PreserveAspectFit
                                    smooth: true
                                }

                                MouseArea {
                                    id: sniMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    onClicked: function(mouse) {
                                        // Screen coordinates, not the bar's own: the application opens its menu there.
                                        var local = sniItem.mapToItem(null, sniItem.width / 2, 0)
                                        var pt = controller.barMenuAnchor(Math.round(local.x))
                                        if (mouse.button === Qt.RightButton || sniItem.modelData.itemIsMenu) {
                                            trayBackend.contextMenuTrayItem(sniItem.modelData.service, sniItem.modelData.path, Math.round(pt.x), Math.round(pt.y))
                                        } else {
                                            trayBackend.activateTrayItem(sniItem.modelData.service, sniItem.modelData.path, Math.round(pt.x), Math.round(pt.y))
                                        }
                                    }
                                }

                                Controls.ToolTip {
                                    visible: sniMouse.containsMouse
                                    text: sniItem.modelData.title
                                    delay: 120
                                    popupType: Controls.Popup.Window
                                    contentItem: Text {
                                        text: sniItem.modelData.title
                                        textFormat: Text.PlainText
                                        font.family: Theme.typography.familyUi
                                        font.pixelSize: Theme.typography.captionSize
                                        font.weight: Font.Medium
                                        color: Theme.colors.textPrimary
                                    }
                                    background: Rectangle {
                                        radius: Theme.radius.xs
                                        color: Theme.colors.bgElevated
                                        border.width: 1
                                        border.color: Theme.colors.glassBorder
                                    }
                                }
                            }
                        }
                    }
                }

                // Deepin-style System Icons Capsule (Real Network Icon + Volume Icon + Power)
                Rectangle {
                    implicitWidth: sysIconsRow.implicitWidth + Theme.spacing.sm * 2
                    implicitHeight: 34
                    radius: Theme.radius.sm
                    color: Qt.rgba(1, 1, 1, 0.07)
                    border.width: 1
                    border.color: Theme.colors.glassBorder

                    RowLayout {
                        id: sysIconsRow
                        anchors.centerIn: parent
                        spacing: 6

                        // Real Network Icon (Wired / Wi-Fi / Offline) -> opens Network & Wi-Fi submenu
                        Rectangle {
                            implicitWidth: 28
                            implicitHeight: 26
                            radius: Theme.radius.xs
                            color: wifiMouse.containsMouse ? Theme.colors.bgHover : "transparent"

                            TrayIcon {
                                anchors.centerIn: parent
                                iconName: trayBackend.networkIcon
                                iconSize: 18
                                tintColor: trayBackend.networkType === "offline" ? Theme.colors.textSecondary : Theme.colors.textPrimary
                            }

                            MouseArea {
                                id: wifiMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                onClicked: function(mouse) {
                                    if (mouse.button === Qt.RightButton) {
                                        AppLauncher.launch(["aether-settings"], ["--page=3"])
                                    } else {
                                        controller.openControlPanelPage(3)
                                    }
                                }
                            }
                            Controls.ToolTip {
                                visible: wifiMouse.containsMouse
                                text: trayBackend.networkLabel
                                delay: 200
                                popupType: Controls.Popup.Window
                                contentItem: Text {
                                    text: trayBackend.networkLabel
                                    textFormat: Text.PlainText // content from other programs: never rich text
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textPrimary
                                }
                            }
                        }

                        // Bluetooth Icon (left-click opens Bluetooth submenu in drawer)
                        Rectangle {
                            visible: trayBackend.bluetoothAvailable
                            implicitWidth: 26
                            implicitHeight: 26
                            radius: Theme.radius.xs
                            color: btTrayMouse.containsMouse ? Theme.colors.bgHover : "transparent"

                            TrayIcon {
                                anchors.centerIn: parent
                                iconName: trayBackend.bluetoothEnabled ? "bluetooth-active-symbolic" : "bluetooth-disabled-symbolic"
                                iconSize: 18
                                tintColor: trayBackend.bluetoothEnabled ? Theme.colors.accentPrimary : Theme.colors.textSecondary
                            }

                            MouseArea {
                                id: btTrayMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: controller.openControlPanelPage(6)
                            }
                            Controls.ToolTip {
                                visible: btTrayMouse.containsMouse
                                text: trayBackend.bluetoothEnabled ? qsTr("Bluetooth activé") : qsTr("Bluetooth désactivé")
                                delay: 200
                                popupType: Controls.Popup.Window
                            }
                        }

                        // Volume Icon (left-click drawer, right-click mute, wheel volume)
                        Rectangle {
                            implicitWidth: 28
                            implicitHeight: 26
                            radius: Theme.radius.xs
                            color: volMouse.containsMouse ? Theme.colors.bgHover : "transparent"

                            TrayIcon {
                                anchors.centerIn: parent
                                iconName: (dock.muted || trayBackend.defaultMuted)
                                    ? "audio-volume-muted-symbolic"
                                    : (trayBackend.defaultVolume >= 65
                                        ? "audio-volume-high-symbolic"
                                        : (trayBackend.defaultVolume >= 25 ? "audio-volume-medium-symbolic" : "audio-volume-low-symbolic"))
                                iconSize: 18
                                tintColor: (dock.muted || trayBackend.defaultMuted) ? Theme.colors.statusWarning : Theme.colors.textPrimary
                            }

                            MouseArea {
                                id: volMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                onClicked: function(mouse) {
                                    if (mouse.button === Qt.RightButton) {
                                        dock.muted = !dock.muted
                                        AppLauncher.launch(["wpctl"], ["set-mute", "@DEFAULT_AUDIO_SINK@", "toggle"])
                                    } else {
                                        controller.openControlPanelPage(4)
                                    }
                                }
                                onWheel: function(wheel) {
                                    var delta = wheel.angleDelta.y > 0 ? 5 : -5
                                    dock.volumePercent = Math.max(0, Math.min(100, dock.volumePercent + delta))
                                    if (dock.volumePercent > 0 && dock.muted) {
                                        dock.muted = false
                                    }
                                    AppLauncher.launch(["wpctl"], ["set-volume", "@DEFAULT_AUDIO_SINK@", (dock.volumePercent / 100.0).toFixed(2)])
                                }
                            }
                        }

                        // Power / Session indicator
                        Rectangle {
                            implicitWidth: 26
                            implicitHeight: 26
                            radius: Theme.radius.xs
                            color: pwrMouse.containsMouse ? Theme.colors.bgHover : "transparent"
                            TrayIcon {
                                anchors.centerIn: parent
                                iconName: "system-shutdown-symbolic"
                                iconSize: 17
                                tintColor: Theme.colors.textPrimary
                            }
                            MouseArea {
                                id: pwrMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: controller.openControlPanelPage(2)
                            }
                            Controls.ToolTip {
                                visible: pwrMouse.containsMouse
                                text: qsTr("Alimentation & Session")
                                delay: 200
                                popupType: Controls.Popup.Window
                            }
                        }
                    }
                }

                // Deepin Notification Center & Control Drawer Trigger
                Rectangle {
                    implicitWidth: notifRow.implicitWidth + Theme.spacing.sm * 2
                    implicitHeight: 34
                    radius: Theme.radius.sm
                    color: notifMouse.containsMouse ? Theme.colors.bgHover : Qt.rgba(1, 1, 1, 0.07)
                    border.width: 1
                    border.color: Theme.colors.glassBorder

                    RowLayout {
                        id: notifRow
                        anchors.centerIn: parent
                        spacing: 5
                        TrayIcon {
                            iconName: trayBackend.doNotDisturb ? "notifications-disabled-symbolic" : "notifications-symbolic"
                            iconSize: 16
                            tintColor: trayBackend.doNotDisturb ? Theme.colors.textSecondary : Theme.colors.textPrimary
                        }
                        Rectangle {
                            visible: trayBackend.notificationCount > 0
                            implicitWidth: 16
                            implicitHeight: 16
                            radius: Theme.radius.pill
                            color: Theme.colors.accentPrimary
                            Text {
                                anchors.centerIn: parent
                                text: trayBackend.notificationCount > 99 ? "99+" : trayBackend.notificationCount.toString()
                                font.family: Theme.typography.familyUi
                                font.pixelSize: 9
                                font.weight: Font.Bold
                                color: Theme.colors.textOnAccent
                            }
                        }
                    }

                    MouseArea {
                        id: notifMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: controller.openControlPanelPage(2)
                    }
                }

                // Clock & Date (click opens Calendrier & Média submenu, Budgie Raven / Deepin style)
                MouseArea {
                    implicitWidth: clockCol.implicitWidth + Theme.spacing.sm
                    implicitHeight: 36
                    hoverEnabled: true
                    onClicked: controller.openControlPanelPage(5)

                    ColumnLayout {
                        id: clockCol
                        anchors.centerIn: parent
                        spacing: 0
                        Text {
                            Layout.alignment: Qt.AlignRight
                            text: dock.timeString
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.captionSize
                            font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                        Text {
                            Layout.alignment: Qt.AlignRight
                            text: dock.dateString
                            font.family: Theme.typography.familyUi
                            font.pixelSize: 10
                            color: Theme.colors.textSecondary
                        }
                    }
                }

                // Deepin-style Control Center Drawer button (replaces old close preview button)
                Rectangle {
                    implicitWidth: 32
                    implicitHeight: 32
                    radius: Theme.radius.sm
                    color: drawerBtnMouse.containsMouse ? Theme.colors.bgHover : Qt.rgba(1, 1, 1, 0.06)
                    border.width: 1
                    border.color: Theme.colors.glassBorder

                    TrayIcon {
                        anchors.centerIn: parent
                        iconName: "open-menu-symbolic"
                        iconSize: 16
                        tintColor: Theme.colors.textPrimary
                    }

                    MouseArea {
                        id: drawerBtnMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onPressed: controller.notePointerPress()
                        onClicked: controller.openControlPanel()
                    }
                    Controls.ToolTip {
                        visible: drawerBtnMouse.containsMouse
                        text: qsTr("Panneau latéral & Paramètres rapides")
                        delay: 250
                        popupType: Controls.Popup.Window
                    }
                }

                // UKUI-style Show Desktop sliver at far right
                Rectangle {
                    implicitWidth: 6
                    implicitHeight: 36
                    radius: 2
                    color: showDesktopMouse.containsMouse ? Theme.colors.accentPrimary : Theme.colors.glassBorder

                    MouseArea {
                        id: showDesktopMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: controller.toggleShowDesktop()
                    }
                }
            }
        }
    }
}
