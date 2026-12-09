pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs as Dialogs
import QtQuick.Effects
import QtQuick.Layouts
import Aether.DesignSystem
import Aether.Components

Window {
    id: settingsWin

    width: 1060
    height: 700
    minimumWidth: 820
    minimumHeight: 540
    visible: true
    title: qsTr("Paramètres Aether")
    color: "transparent"

    property int currentPage: typeof initialSettingsPage !== "undefined" ? initialSettingsPage : 0
    property string navSearch: ""
    property string appSearch: ""
    property string timeNow: ""
    property string dateNow: ""

    component SidebarIcon : Item {
        id: sIconRoot
        required property string iconName
        property color tintColor: Theme.colors.textPrimary
        property int iconSize: 16

        implicitWidth: iconSize
        implicitHeight: iconSize

        Image {
            id: rawSvg
            anchors.fill: parent
            sourceSize: Qt.size(sIconRoot.iconSize * 2, sIconRoot.iconSize * 2)
            source: "image://theme/" + sIconRoot.iconName
            fillMode: Image.PreserveAspectFit
            smooth: true
            visible: false
        }

        MultiEffect {
            source: rawSvg
            anchors.fill: rawSvg
            colorization: 1.0
            colorizationColor: sIconRoot.tintColor
        }
    }

    SystemInfoHelper {
        id: sysInfo
    }

    NetworkManagerHelper {
        id: netHelper
    }

    KeyboardLayoutHelper {
        id: kbdHelper
    }

    // Sets the wallpaper from a path after checking it is an image the wallpaper window can show.
    property string wallpaperError: ""
    function chooseWallpaper(path) {
        var p = path.trim()
        if (p.length === 0) { AetherSettings.wallpaperPath = ""; wallpaperError = ""; return }
        if (!sysInfo.isUsableWallpaper(p)) {
            wallpaperError = qsTr("Ce fichier n'est pas une image utilisable (JPEG, PNG, WebP ou BMP, 100 Mo au plus).")
            return
        }
        wallpaperError = ""
        AetherSettings.wallpaperPath = p
    }

    Dialogs.FileDialog {
        id: wallpaperDialog
        title: qsTr("Choisir un fond d'écran")
        nameFilters: [qsTr("Images (*.jpg *.jpeg *.png *.webp *.bmp)")]
        onAccepted: settingsWin.chooseWallpaper(decodeURIComponent(selectedFile.toString().replace(/^file:\/\//, "")))
    }

    Dialogs.FileDialog {
        id: vpnFileDialog
        title: qsTr("Importer un VPN")
        nameFilters: [qsTr("Configurations VPN (*.ovpn *.conf)")]
        onAccepted: netHelper.importVpn(selectedFile.toString().replace(/^file:\/\//, ""))
    }

    SystemTrayBackend {
        id: trayBackend
        Component.onCompleted: {
            if (settingsWin.currentPage === 3) scanWifi()
            if (settingsWin.currentPage === 6) refreshBluetooth()
            if (settingsWin.currentPage === 7) refreshAudio()
        }
    }

    DesktopAppModel {
        id: appModel
    }

    AetherConfirmDialog {
        id: confirmAction
    }

    Timer {
        interval: 1000
        running: settingsWin.currentPage === 11
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            var now = new Date()
            var loc = Qt.locale()
            // The session's short time format with the seconds added after the minutes.
            settingsWin.timeNow = loc.toString(now, loc.timeFormat(Locale.ShortFormat).replace("mm", "mm:ss"))
            settingsWin.dateNow = loc.toString(now, loc.dateFormat(Locale.LongFormat))
        }
    }

    Component.onCompleted: {
        if (settingsWin.currentPage === 17) settingsWin.currentPage = 3
    }

    readonly property var allCategories: [
        { idx: 3,  section: "Connectivité",    icon: "network-wireless-signal-excellent-symbolic", label: "Réseau, Wi-Fi & VPN",       keys: "wifi reseau ethernet ip dhcp dns vpn openvpn wireguard passerelle fixe adresse manuel connexion" },
        { idx: 6,  section: "Connectivité",    icon: "bluetooth-active-symbolic",                  label: "Bluetooth",                 keys: "bluetooth audio peripheriques" },
        { idx: 0,  section: "Personnalisation",icon: "preferences-desktop-theme-symbolic",         label: "Apparence & Verre",         keys: "theme sombre clair verre fond curseur souris pointeur lumiere nocturne bleue nuit" },
        { idx: 1,  section: "Personnalisation",icon: "view-grid-symbolic",                         label: "Barre & Dock",              keys: "barre taches dock epingle hauteur" },
        { idx: 7,  section: "Périphériques",   icon: "audio-volume-high-symbolic",                 label: "Son",                       keys: "son volume audio micro sortie entree" },
        { idx: 2,  section: "Périphériques",   icon: "video-display-symbolic",                     label: "Écrans & Fenêtres",         keys: "ecran moniteur resolution fenetre snap" },
        { idx: 12, section: "Périphériques",   icon: "input-mouse-symbolic",                       label: "Souris & Pavé tactile",     keys: "souris pointeur vitesse pave tactile touchpad defilement gaucher" },
        { idx: 4,  section: "Périphériques",   icon: "input-keyboard-symbolic",                    label: "Clavier & Raccourcis",      keys: "clavier raccourcis touches" },
        { idx: 10, section: "Applications",    icon: "view-app-grid-symbolic",                     label: "Applications",              keys: "applications logiciels epingler" },
        { idx: 14, section: "Applications",    icon: "preferences-desktop-default-applications-symbolic", label: "Applications par défaut", keys: "defaut navigateur fichiers editeur xdg" },
        { idx: 13, section: "Applications",    icon: "system-run-symbolic",                        label: "Démarrage automatique",     keys: "autostart demarrage lancement session" },
        { idx: 9,  section: "Système",         icon: "notifications-symbolic",                     label: "Notifications",             keys: "notifications ne pas deranger" },
        { idx: 8,  section: "Système",         icon: "system-shutdown-symbolic",                   label: "Alimentation & Session",    keys: "energie batterie profil performance verrouiller session" },
        { idx: 16, section: "Système",         icon: "drive-harddisk-symbolic",                    label: "Stockage & Disques",        keys: "stockage disque espace partition volume ssd" },
        { idx: 15, section: "Système",         icon: "security-high-symbolic",                     label: "Utilisateurs & Sécurité",   keys: "utilisateur compte securite selinux pare-feu firewall" },
        { idx: 11, section: "Système",         icon: "preferences-system-time-symbolic",           label: "Date, Heure & Région",      keys: "date heure fuseau horaire langue region format 24h" },
        { idx: 5,  section: "Système",         icon: "help-about-symbolic",                        label: "À propos",                  keys: "apropos systeme fedora noyau cpu ram" }
    ]

    // Search ignores case and accents: "thème", "theme" and "THEME" all find the appearance page.
    function plainText(text) {
        return text.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "")
    }

    function filteredCategories() {
        var q = settingsWin.plainText(settingsWin.navSearch.trim())
        if (q.length === 0) return settingsWin.allCategories
        var res = []
        for (var i = 0; i < settingsWin.allCategories.length; ++i) {
            var item = settingsWin.allCategories[i]
            if (settingsWin.plainText(item.label).indexOf(q) !== -1 || item.keys.indexOf(q) !== -1) {
                res.push(item)
            }
        }
        return res
    }

    function openPage(idx) {
        // Page 17 (connection profiles) used to be a page of its own: it is now a section of the network page.
        if (idx === 17) idx = 3
        settingsWin.currentPage = idx
        if (idx === 2) sysInfo.refreshDisplays()
        if (idx === 3) { sysInfo.refreshNetwork(); trayBackend.refreshNetwork(); trayBackend.scanWifi() }
        if (idx === 6) trayBackend.refreshBluetooth()
        if (idx === 7) trayBackend.refreshAudio()
        if (idx === 8) sysInfo.refreshPowerProfile()
        if (idx === 12) sysInfo.refreshInputSettings()
        if (idx === 13) sysInfo.refreshAutostart()
        if (idx === 15) sysInfo.refreshSecurityInfo()
        if (idx === 16) sysInfo.refreshStorage()
    }

    GlassBlur {
        targetWindow: settingsWin
        enabled: Theme.windowEffectEnabled && !Theme.isHighContrast
        cornerRadius: 0
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.colors.glassTint
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // 1. GNOME Settings-style Left Sidebar
        Rectangle {
            Layout.fillHeight: true
            implicitWidth: 260
            color: Qt.rgba(0, 0, 0, Theme.isDark ? 0.24 : 0.06)

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacing.md
                spacing: Theme.spacing.sm

                Text {
                    text: qsTr("Paramètres")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.titleLargeSize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                    Layout.leftMargin: Theme.spacing.xs
                }

                AetherTextField {
                    Layout.fillWidth: true
                    placeholderText: qsTr("Rechercher un paramètre…")
                    text: settingsWin.navSearch
                    onTextChanged: settingsWin.navSearch = text
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 2
                    model: settingsWin.filteredCategories()

                    delegate: Rectangle {
                        id: pageItem
                        required property var modelData
                        width: ListView.view.width
                        height: 38
                        radius: Theme.radius.sm
                        color: settingsWin.currentPage === modelData.idx
                            ? Theme.colors.accentPrimary
                            : (pageMouse.containsMouse ? Theme.colors.bgHover : "transparent")

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacing.sm
                            anchors.rightMargin: Theme.spacing.sm
                            spacing: Theme.spacing.sm

                            SidebarIcon {
                                iconName: pageItem.modelData.icon
                                iconSize: 16
                                tintColor: settingsWin.currentPage === pageItem.modelData.idx
                                    ? Theme.colors.textOnAccent
                                    : Theme.colors.textPrimary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: pageItem.modelData.label
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                font.weight: settingsWin.currentPage === pageItem.modelData.idx ? Font.DemiBold : Font.Normal
                                color: settingsWin.currentPage === pageItem.modelData.idx
                                    ? Theme.colors.textOnAccent
                                    : Theme.colors.textPrimary
                                elide: Text.ElideRight
                            }
                        }

                        MouseArea {
                            id: pageMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: settingsWin.openPage(pageItem.modelData.idx)
                        }
                    }
                }
            }
        }

        Rectangle { Layout.fillHeight: true; implicitWidth: 1; color: Theme.colors.glassBorder }

        // 2. Main Settings Content Area
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            // Page 0: Apparence & Verre (scrolls: it holds more cards than the smallest window shows)
            Flickable {
                visible: settingsWin.currentPage === 0
                anchors.fill: parent
                contentWidth: width
                contentHeight: appearanceCol.implicitHeight + Theme.spacing.xl * 2
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Controls.ScrollBar.vertical: Controls.ScrollBar {}

            ColumnLayout {
                id: appearanceCol
                x: Theme.spacing.xl
                y: Theme.spacing.xl
                width: parent.width - Theme.spacing.xl * 2
                spacing: Theme.spacing.lg

                Text {
                    text: qsTr("Apparence & Effet Verre")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.titleLargeSize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: themeCol.implicitHeight + Theme.spacing.lg * 2
                    ColumnLayout {
                        id: themeCol
                        anchors.fill: parent
                        spacing: Theme.spacing.md

                        Text {
                            text: qsTr("Style d'interface")
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.bodySize
                            font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }

                        RowLayout {
                            spacing: Theme.spacing.sm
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

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.md
                            Text {
                                text: qsTr("Transparence du verre")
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

                        AetherSwitch {
                            text: qsTr("Activer le flou de fenêtre (KWin)")
                            checked: Theme.windowEffectEnabled
                            onToggled: Theme.windowEffectEnabled = checked
                        }

                        AetherSwitch {
                            text: qsTr("Réduire les animations (Accessibilité)")
                            checked: Theme.reducedMotion
                            onToggled: Theme.reducedMotion = checked
                        }

                        Text {
                            text: qsTr("Fond d'écran")
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.bodySize
                            font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.md

                            Rectangle {
                                implicitWidth: 160
                                implicitHeight: 90
                                radius: Theme.radius.sm
                                color: Theme.colors.bgElevated
                                border.width: 1
                                border.color: Theme.colors.borderSubtle
                                clip: true
                                Image {
                                    anchors.fill: parent
                                    visible: AetherSettings.wallpaperPath.length > 0
                                    source: AetherSettings.wallpaperPath.length > 0
                                        ? "file://" + AetherSettings.wallpaperPath.split("/").map(encodeURIComponent).join("/") : ""
                                    fillMode: Image.PreserveAspectCrop
                                    sourceSize.width: 320
                                    asynchronous: true
                                }
                                Text {
                                    anchors.centerIn: parent
                                    visible: AetherSettings.wallpaperPath.length === 0
                                    text: qsTr("Aurore Aether")
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textSecondary
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing.sm
                                Text {
                                    Layout.fillWidth: true
                                    text: AetherSettings.wallpaperPath.length > 0 ? AetherSettings.wallpaperPath : qsTr("Fond par défaut (Aurore Aether)")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideMiddle
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textSecondary
                                }
                                RowLayout {
                                    spacing: Theme.spacing.sm
                                    AetherButton {
                                        text: qsTr("Choisir une image…")
                                        variant: AetherButton.Variant.Primary
                                        onClicked: wallpaperDialog.open()
                                    }
                                    AetherButton {
                                        text: qsTr("Fond par défaut")
                                        variant: AetherButton.Variant.Secondary
                                        enabled: AetherSettings.wallpaperPath.length > 0
                                        onClicked: settingsWin.chooseWallpaper("")
                                    }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    visible: settingsWin.wallpaperError.length > 0
                                    wrapMode: Text.Wrap
                                    text: settingsWin.wallpaperError
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.statusDanger
                                }
                            }
                        }
                    }
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: cursorCol.implicitHeight + Theme.spacing.lg * 2
                    ColumnLayout {
                        id: cursorCol
                        anchors.fill: parent
                        spacing: Theme.spacing.md

                        Text {
                            text: qsTr("Curseur de la souris")
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.bodySize
                            font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }

                        Flow {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.sm
                            Repeater {
                                model: sysInfo.cursorThemes
                                delegate: AetherButton {
                                    id: cursorBtn
                                    required property var modelData
                                    implicitHeight: 30
                                    text: cursorBtn.modelData.name
                                    variant: sysInfo.cursorTheme === cursorBtn.modelData.id
                                        ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                    onClicked: sysInfo.setCursor(cursorBtn.modelData.id, sysInfo.cursorSize)
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.sm
                            Text {
                                text: qsTr("Taille")
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textSecondary
                            }
                            Repeater {
                                model: [16, 24, 32, 48, 64]
                                delegate: AetherButton {
                                    id: sizeBtn
                                    required property int modelData
                                    implicitHeight: 26
                                    text: sizeBtn.modelData + " px"
                                    variant: sysInfo.cursorSize === sizeBtn.modelData
                                        ? AetherButton.Variant.Primary : AetherButton.Variant.Ghost
                                    enabled: sysInfo.cursorTheme.length > 0
                                    onClicked: sysInfo.setCursor(sysInfo.cursorTheme, sizeBtn.modelData)
                                }
                            }
                            Item { Layout.fillWidth: true }
                        }

                        Text {
                            Layout.fillWidth: true
                            visible: sysInfo.cursorThemes.length === 0
                            text: qsTr("Aucun thème de curseur trouvé.")
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.captionSize
                            color: Theme.colors.textSecondary
                        }
                    }
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: nightCol.implicitHeight + Theme.spacing.lg * 2
                    ColumnLayout {
                        id: nightCol
                        anchors.fill: parent
                        spacing: Theme.spacing.md

                        AetherSwitch {
                            text: qsTr("Lumière nocturne (réduit la lumière bleue des écrans)")
                            checked: sysInfo.nightLightActive
                            onToggled: sysInfo.setNightLight(checked, sysInfo.nightLightTemperature)
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.md
                            enabled: sysInfo.nightLightActive
                            opacity: enabled ? 1.0 : 0.5
                            Text {
                                text: qsTr("Température (%1 K)").arg(Math.round(nightSlider.value))
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textSecondary
                            }
                            Controls.Slider {
                                id: nightSlider
                                Layout.fillWidth: true
                                from: 2500
                                to: 6000
                                stepSize: 100
                                value: sysInfo.nightLightTemperature
                                onMoved: sysInfo.setNightLight(true, Math.round(value))
                            }
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }
            }

            // Page 1: Barre & Dock
            ColumnLayout {
                visible: settingsWin.currentPage === 1
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                Text {
                    text: qsTr("Barre des tâches & Dock")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.titleLargeSize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: dockCol.implicitHeight + Theme.spacing.lg * 2
                    ColumnLayout {
                        id: dockCol
                        anchors.fill: parent
                        spacing: Theme.spacing.sm

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.sm
                            Text {
                                Layout.preferredWidth: 140
                                text: qsTr("Style & Position")
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                font.weight: Font.DemiBold
                                color: Theme.colors.textPrimary
                            }
                            AetherButton {
                                implicitHeight: 30
                                text: qsTr("Barre complète")
                                variant: AetherSettings.dockFullWidth ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: AetherSettings.dockFullWidth = true
                            }
                            AetherButton {
                                implicitHeight: 30
                                text: qsTr("Dock pilule")
                                variant: !AetherSettings.dockFullWidth ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: AetherSettings.dockFullWidth = false
                            }
                            AetherButton {
                                implicitHeight: 30
                                text: qsTr("Bas")
                                variant: AetherSettings.dockPosition === "bottom" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: AetherSettings.dockPosition = "bottom"
                            }
                            AetherButton {
                                implicitHeight: 30
                                text: qsTr("Haut")
                                variant: AetherSettings.dockPosition === "top" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: AetherSettings.dockPosition = "top"
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.sm
                            Text {
                                Layout.preferredWidth: 140
                                text: qsTr("Alignement")
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                font.weight: Font.DemiBold
                                color: Theme.colors.textPrimary
                            }
                            AetherButton {
                                implicitHeight: 30
                                text: qsTr("À gauche (avec Démarrer)")
                                variant: !AetherSettings.dockCentered ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: AetherSettings.dockCentered = false
                            }
                            AetherButton {
                                implicitHeight: 30
                                text: qsTr("Centrées")
                                variant: AetherSettings.dockCentered ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: AetherSettings.dockCentered = true
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.md
                            Text {
                                Layout.preferredWidth: 140
                                text: qsTr("Hauteur (%1 px)").arg(AetherSettings.dockHeight)
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textSecondary
                            }
                            Controls.Slider {
                                Layout.fillWidth: true
                                from: 40; to: 84; stepSize: 2
                                value: AetherSettings.dockHeight
                                onMoved: AetherSettings.dockHeight = Math.round(value)
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.md
                            Text {
                                Layout.preferredWidth: 140
                                text: qsTr("Marges / Largeur (%1 px)").arg(AetherSettings.dockSideMargin)
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textSecondary
                            }
                            Controls.Slider {
                                Layout.fillWidth: true
                                from: 0; to: 240; stepSize: 4
                                value: AetherSettings.dockSideMargin
                                onMoved: AetherSettings.dockSideMargin = Math.round(value)
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.md
                            Text {
                                Layout.preferredWidth: 140
                                text: qsTr("Arrondi des coins (%1 px)").arg(AetherSettings.dockCornerRadius)
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textSecondary
                            }
                            Controls.Slider {
                                Layout.fillWidth: true
                                from: 0; to: 32; stepSize: 2
                                value: AetherSettings.dockCornerRadius
                                onMoved: AetherSettings.dockCornerRadius = Math.round(value)
                            }
                        }

                        AetherSwitch {
                            text: qsTr("Utiliser le logo de la distribution (au lieu du logo Aether)")
                            checked: AetherSettings.useDistroLogo
                            onToggled: AetherSettings.useDistroLogo = checked
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: qsTr("Applications épinglées (%1)").arg(AetherSettings.pinnedApps.length)
                        font.family: Theme.typography.familyUi
                        font.pixelSize: Theme.typography.titleMediumSize
                        font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    Item { Layout.fillWidth: true }
                    AetherButton {
                        implicitHeight: 28
                        text: qsTr("Ajouter depuis Applications")
                        variant: AetherButton.Variant.Secondary
                        onClicked: settingsWin.openPage(10)
                    }
                    AetherButton {
                        implicitHeight: 28
                        text: qsTr("Réinitialiser")
                        variant: AetherButton.Variant.Ghost
                        onClicked: AetherSettings.resetPinnedApps()
                    }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: AetherSettings.pinnedApps

                    delegate: AetherCard {
                        id: pinnedRow
                        required property var modelData
                        required property int index
                        width: ListView.view.width
                        height: 48

                        RowLayout {
                            anchors.fill: parent
                            spacing: Theme.spacing.sm
                            Text {
                                Layout.fillWidth: true
                                text: pinnedRow.modelData.label
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textPrimary
                                elide: Text.ElideRight
                            }
                            AetherButton {
                                implicitHeight: 26
                                text: "↑"
                                enabled: pinnedRow.index > 0
                                variant: AetherButton.Variant.Ghost
                                onClicked: AetherSettings.movePinnedApp(pinnedRow.index, pinnedRow.index - 1)
                            }
                            AetherButton {
                                implicitHeight: 26
                                text: "↓"
                                enabled: pinnedRow.index < AetherSettings.pinnedApps.length - 1
                                variant: AetherButton.Variant.Ghost
                                onClicked: AetherSettings.movePinnedApp(pinnedRow.index, pinnedRow.index + 1)
                            }
                            AetherButton {
                                implicitHeight: 26
                                text: "✕"
                                variant: AetherButton.Variant.Danger
                                onClicked: AetherSettings.unpinApp(pinnedRow.modelData.id)
                            }
                        }
                    }
                }
            }

            // Page 2: Écrans & Fenêtres
            ColumnLayout {
                visible: settingsWin.currentPage === 2
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Écrans & Gestion des fenêtres")
                        font.family: Theme.typography.familyUi
                        font.pixelSize: Theme.typography.titleLargeSize
                        font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        text: qsTr("Actualiser")
                        variant: AetherButton.Variant.Secondary
                        onClicked: sysInfo.refreshDisplays()
                    }
                    AetherButton {
                        text: qsTr("Dispositions multi-fenêtres")
                        variant: AetherButton.Variant.Primary
                        onClicked: AppLauncher.launch(["aether-snap-layouts"])
                    }
                }

                // Interactive 2D Display Arrangement Canvas (Drag & Drop with Magnetic Snap)
                AetherCard {
                    id: dispCanvasCard
                    Layout.fillWidth: true
                    Layout.preferredHeight: 230
                    elevated: true

                    property real canvasScale: 0.065
                    property var draftPositions: []
                    property bool layoutDirty: false

                    function resetDraft() {
                        var arr = []
                        for (var i = 0; i < sysInfo.displays.length; ++i) {
                            var d = sysInfo.displays[i]
                            arr.push({
                                name: d.name,
                                x: d.x,
                                y: d.y,
                                width: d.width,
                                height: d.height,
                                primary: d.primary,
                                resolution: d.resolution
                            })
                        }
                        draftPositions = arr
                        layoutDirty = false
                    }

                    function snapPosition(idx, rawCanvasX, rawCanvasY) {
                        var originX = 120
                        var originY = 45
                        var me = draftPositions[idx]
                        var myW = me.width * canvasScale
                        var myH = me.height * canvasScale
                        var cx = rawCanvasX
                        var cy = rawCanvasY
                        var snapDist = 12

                        for (var j = 0; j < draftPositions.length; ++j) {
                            if (j === idx) continue
                            var o = draftPositions[j]
                            var ox = originX + o.x * canvasScale
                            var oy = originY + o.y * canvasScale
                            var ow = o.width * canvasScale
                            var oh = o.height * canvasScale

                            // Snap X edges (right-of, left-of, align-left, align-right)
                            if (Math.abs(cx - (ox + ow)) < snapDist) cx = ox + ow
                            else if (Math.abs((cx + myW) - ox) < snapDist) cx = ox - myW
                            else if (Math.abs(cx - ox) < snapDist) cx = ox
                            else if (Math.abs((cx + myW) - (ox + ow)) < snapDist) cx = ox + ow - myW

                            // Snap Y edges (below, above, align-top, align-bottom)
                            if (Math.abs(cy - (oy + oh)) < snapDist) cy = oy + oh
                            else if (Math.abs((cy + myH) - oy) < snapDist) cy = oy - myH
                            else if (Math.abs(cy - oy) < snapDist) cy = oy
                            else if (Math.abs((cy + myH) - (oy + oh)) < snapDist) cy = oy + oh - myH
                        }

                        var copy = draftPositions.slice()
                        copy[idx] = Object.assign({}, me, {
                            x: Math.round((cx - originX) / canvasScale),
                            y: Math.round((cy - originY) / canvasScale)
                        })
                        draftPositions = copy
                        layoutDirty = true
                    }

                    Component.onCompleted: resetDraft()
                    Connections {
                        target: sysInfo
                        function onDisplaysChanged() { dispCanvasCard.resetDraft() }
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: Theme.spacing.xs

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Glissez-déposez les écrans pour ajuster leur position exacte")
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.captionSize
                                font.weight: Font.DemiBold
                                color: Theme.colors.textSecondary
                            }
                            AetherButton {
                                visible: dispCanvasCard.layoutDirty
                                implicitHeight: 24
                                text: qsTr("Réinitialiser")
                                variant: AetherButton.Variant.Ghost
                                onClicked: dispCanvasCard.resetDraft()
                            }
                            AetherButton {
                                visible: dispCanvasCard.layoutDirty
                                implicitHeight: 24
                                text: qsTr("Appliquer la disposition")
                                variant: AetherButton.Variant.Primary
                                onClicked: sysInfo.applyDisplayPositions(dispCanvasCard.draftPositions)
                            }
                        }

                        Item {
                            id: dragArena
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true

                            Repeater {
                                model: dispCanvasCard.draftPositions
                                delegate: Rectangle {
                                    id: previewMon
                                    required property var modelData
                                    required property int index

                                    readonly property int originX: 120
                                    readonly property int originY: 45

                                    x: originX + modelData.x * dispCanvasCard.canvasScale
                                    y: originY + modelData.y * dispCanvasCard.canvasScale
                                    width: Math.max(88, Math.round(modelData.width * dispCanvasCard.canvasScale))
                                    height: Math.max(54, Math.round(modelData.height * dispCanvasCard.canvasScale))
                                    radius: Theme.radius.sm
                                    color: previewMon.modelData.primary
                                        ? Qt.rgba(Theme.colors.accentPrimary.r, Theme.colors.accentPrimary.g, Theme.colors.accentPrimary.b, 0.30)
                                        : Qt.rgba(1, 1, 1, 0.10)
                                    border.width: dragMonMouse.pressed ? 2 : 1.5
                                    border.color: (previewMon.modelData.primary || dragMonMouse.pressed)
                                        ? Theme.colors.accentPrimary
                                        : Theme.colors.glassBorder

                                    ColumnLayout {
                                        anchors.centerIn: parent
                                        width: parent.width - 8
                                        spacing: 1
                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignHCenter
                                            text: (previewMon.index + 1) + ". " + previewMon.modelData.name
                                            font.family: Theme.typography.familyUi
                                            font.pixelSize: 11
                                            font.weight: Font.Bold
                                            color: Theme.colors.textPrimary
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            Layout.alignment: Qt.AlignHCenter
                                            text: previewMon.modelData.resolution
                                            font.family: Theme.typography.familyMono
                                            font.pixelSize: 9
                                            color: Theme.colors.textSecondary
                                        }
                                        Text {
                                            Layout.alignment: Qt.AlignHCenter
                                            text: "(" + previewMon.modelData.x + ", " + previewMon.modelData.y + ")"
                                            font.family: Theme.typography.familyMono
                                            font.pixelSize: 9
                                            color: previewMon.modelData.primary ? Theme.colors.accentPrimary : Theme.colors.textSecondary
                                        }
                                    }

                                    MouseArea {
                                        id: dragMonMouse
                                        anchors.fill: parent
                                        cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                                        drag.target: previewMon
                                        drag.axis: Drag.XAndYAxis
                                        drag.minimumX: 4
                                        drag.minimumY: 4
                                        drag.maximumX: dragArena.width - previewMon.width - 4
                                        drag.maximumY: dragArena.height - previewMon.height - 4
                                        onReleased: dispCanvasCard.snapPosition(previewMon.index, previewMon.x, previewMon.y)
                                    }
                                }
                            }
                        }
                    }
                }

                // Per-Monitor Settings Cards
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.sm
                    model: sysInfo.displays
                    delegate: AetherCard {
                        id: dispCard
                        required property var modelData
                        required property int index
                        width: ListView.view.width
                        height: dispCol.implicitHeight + Theme.spacing.md * 2
                        elevated: dispCard.modelData.primary

                        ColumnLayout {
                            id: dispCol
                            anchors.fill: parent
                            spacing: Theme.spacing.sm

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing.md

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: dispCard.modelData.name + " (" + dispCard.modelData.resolution + " · " + dispCard.modelData.refreshRate + ")"
                                        font.family: Theme.typography.familyUi
                                        font.pixelSize: Theme.typography.bodySize
                                        font.weight: Font.DemiBold
                                        color: Theme.colors.textPrimary
                                    }
                                    Text {
                                        text: qsTr("Position : %1, %2 · Échelle : %3").arg(dispCard.modelData.x).arg(dispCard.modelData.y).arg(dispCard.modelData.scale)
                                        font.family: Theme.typography.familyUi
                                        font.pixelSize: Theme.typography.captionSize
                                        color: Theme.colors.textSecondary
                                    }
                                }

                                Controls.CheckBox {
                                    text: qsTr("Écran principal")
                                    checked: dispCard.modelData.primary
                                    onClicked: sysInfo.setPrimaryDisplay(dispCard.modelData.name)
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing.xs

                                AetherButton {
                                    visible: sysInfo.displays.length > 1
                                    implicitHeight: 28
                                    text: qsTr("← Placer à gauche")
                                    enabled: dispCard.index > 0
                                    variant: AetherButton.Variant.Secondary
                                    onClicked: sysInfo.moveDisplay(dispCard.modelData.name, -1)
                                }
                                AetherButton {
                                    visible: sysInfo.displays.length > 1
                                    implicitHeight: 28
                                    text: qsTr("Placer à droite →")
                                    enabled: dispCard.index < sysInfo.displays.length - 1
                                    variant: AetherButton.Variant.Secondary
                                    onClicked: sysInfo.moveDisplay(dispCard.modelData.name, 1)
                                }

                                Item { Layout.fillWidth: true }

                                Text {
                                    text: qsTr("Échelle :")
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textSecondary
                                }
                                Repeater {
                                    model: [1.0, 1.25, 1.5, 2.0]
                                    delegate: AetherButton {
                                        id: scaleBtn
                                        required property double modelData
                                        implicitHeight: 26
                                        text: Math.round(scaleBtn.modelData * 100) + "%"
                                        variant: Math.abs(dispCard.modelData.scaleFactor - scaleBtn.modelData) < 0.05
                                            ? AetherButton.Variant.Primary
                                            : AetherButton.Variant.Ghost
                                        onClicked: sysInfo.setDisplayScale(dispCard.modelData.name, scaleBtn.modelData)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Page 3: Réseau, Wi-Fi & VPN: everything about the network on one page
            Flickable {
                id: netPage
                visible: settingsWin.currentPage === 3
                anchors.fill: parent
                contentWidth: width
                contentHeight: netCol.implicitHeight + Theme.spacing.xl * 2
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Controls.ScrollBar.vertical: Controls.ScrollBar {}

                // Editable copy of the selected connection profile.
                property string fMethod4: "auto"
                property string fAddress: ""
                property string fPrefix: "24"
                property string fGateway: ""
                property string fDns: ""
                property bool fIgnoreAutoDns: false
                property string fMethod6: "auto"
                property bool fAutoconnect: true
                readonly property bool isVpn: netHelper.current.kind === "vpn" || netHelper.current.kind === "wireguard"

                function loadForm() {
                    var c = netHelper.current
                    fMethod4 = c.method4 || "auto"
                    fAddress = c.address || ""
                    fPrefix = String(c.prefix || 24)
                    fGateway = c.gateway || ""
                    fDns = c.dns || ""
                    fIgnoreAutoDns = c.ignoreAutoDns === true
                    fMethod6 = c.method6 || "auto"
                    fAutoconnect = c.autoconnect !== false
                }

                Connections {
                    target: netHelper
                    function onCurrentChanged() { netPage.loadForm() }
                }

                onVisibleChanged: if (visible) netHelper.refresh()

                ColumnLayout {
                    id: netCol
                    x: Theme.spacing.xl
                    y: Theme.spacing.xl
                    width: netPage.width - Theme.spacing.xl * 2
                    spacing: Theme.spacing.md

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Réseau, Wi-Fi & VPN")
                            font.family: Theme.typography.familyUi
                            font.pixelSize: Theme.typography.titleLargeSize
                            font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                        AetherButton {
                            text: qsTr("Actualiser")
                            variant: AetherButton.Variant.Secondary
                            onClicked: { sysInfo.refreshNetwork(); trayBackend.refreshNetwork(); trayBackend.scanWifi(); netHelper.refresh() }
                        }
                        AetherButton {
                            text: qsTr("Importer un VPN…")
                            variant: AetherButton.Variant.Primary
                            onClicked: vpnFileDialog.open()
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: netHelper.message.length > 0
                        text: netHelper.message
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                        color: netHelper.messageIsError ? Theme.colors.statusDanger : Theme.colors.statusSuccess
                    }

                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: wifiSetCol.implicitHeight + Theme.spacing.md * 2
                        ColumnLayout {
                            id: wifiSetCol
                            anchors.fill: parent
                            spacing: Theme.spacing.xs
                            Text {
                                text: qsTr("État actuel : ") + trayBackend.networkLabel
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                color: Theme.colors.textPrimary
                            }
                            AetherSwitch {
                                text: qsTr("Activer le Wi-Fi")
                                checked: trayBackend.wifiEnabled
                                onToggled: trayBackend.setWifiEnabled(checked)
                            }
                        }
                    }

                    Text {
                        text: qsTr("Réseaux Wi-Fi à proximité")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleMediumSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: trayBackend.wifiNetworks.length === 0
                        text: trayBackend.wifiEnabled ? qsTr("Aucun réseau Wi-Fi détecté.") : qsTr("Le Wi-Fi est désactivé.")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                        color: Theme.colors.textSecondary
                    }

                    Repeater {
                        model: trayBackend.wifiNetworks
                        delegate: AetherCard {
                            id: wifiItem
                            required property var modelData
                            // A protected network seen for the first time needs its passphrase; one that has a
                            // profile (or no protection) connects directly.
                            readonly property bool isOpen: wifiItem.modelData.security === qsTr("Ouvert")
                            readonly property bool hasProfile: netHelper.connections.some(function(c) {
                                return c.kind === "wifi" && c.name === wifiItem.modelData.ssid })
                            property bool askPassword: false
                            Layout.fillWidth: true
                            Layout.preferredHeight: wifiItem.askPassword ? 98 : 46
                            elevated: wifiItem.modelData.active
                            ColumnLayout {
                                anchors.fill: parent
                                spacing: Theme.spacing.xs
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: Theme.spacing.sm
                                    Text {
                                        Layout.fillWidth: true
                                        text: wifiItem.modelData.ssid
                                        textFormat: Text.PlainText
                                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                        font.weight: wifiItem.modelData.active ? Font.Bold : Font.Normal
                                        color: wifiItem.modelData.active ? Theme.colors.accentPrimary : Theme.colors.textPrimary
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: wifiItem.modelData.security
                                        textFormat: Text.PlainText
                                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                        color: Theme.colors.textSecondary
                                    }
                                    Text {
                                        text: wifiItem.modelData.signal + "%"
                                        font.family: Theme.typography.familyMono; font.pixelSize: 11
                                        color: Theme.colors.textSecondary
                                    }
                                    AetherButton {
                                        implicitHeight: 26
                                        text: wifiItem.modelData.active ? qsTr("Connecté") : qsTr("Connecter")
                                        enabled: !wifiItem.modelData.active
                                        variant: wifiItem.modelData.active ? AetherButton.Variant.Ghost : AetherButton.Variant.Primary
                                        onClicked: {
                                            if (wifiItem.isOpen || wifiItem.hasProfile) {
                                                trayBackend.connectWifi(wifiItem.modelData.ssid)
                                            } else {
                                                wifiItem.askPassword = !wifiItem.askPassword
                                            }
                                        }
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    visible: wifiItem.askPassword
                                    spacing: Theme.spacing.sm
                                    AetherTextField {
                                        id: wifiPassword
                                        Layout.fillWidth: true
                                        echoMode: TextInput.Password
                                        placeholderText: qsTr("Phrase secrète du réseau")
                                        onAccepted: wifiConnectBtn.clicked()
                                    }
                                    AetherButton {
                                        id: wifiConnectBtn
                                        text: qsTr("Se connecter")
                                        variant: AetherButton.Variant.Primary
                                        enabled: wifiPassword.text.length >= 8
                                        onClicked: {
                                            netHelper.connectWifi(wifiItem.modelData.ssid, wifiPassword.text)
                                            wifiPassword.text = ""
                                            wifiItem.askPassword = false
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: Theme.spacing.sm
                        text: qsTr("Connexions, adresse IP & VPN")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleMediumSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: !netHelper.available
                        text: qsTr("NetworkManager (nmcli) n'est pas installé : les connexions ne sont pas modifiables.")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                        color: Theme.colors.statusWarning
                    }

                    Repeater {
                        model: netHelper.connections
                        delegate: AetherCard {
                            id: connCard
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 52
                            elevated: netHelper.current.uuid === connCard.modelData.uuid
                            RowLayout {
                                anchors.fill: parent
                                spacing: Theme.spacing.sm
                                Rectangle {
                                    implicitWidth: 8; implicitHeight: 8; radius: 4
                                    color: connCard.modelData.active ? Theme.colors.statusSuccess : Theme.colors.textSecondary
                                    opacity: connCard.modelData.active ? 1.0 : 0.35
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 0
                                    Text {
                                        Layout.fillWidth: true
                                        text: connCard.modelData.name
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                        font.weight: connCard.modelData.active ? Font.DemiBold : Font.Normal
                                        color: Theme.colors.textPrimary
                                    }
                                    Text {
                                        text: connCard.modelData.kind === "ethernet" ? qsTr("Ethernet")
                                            : connCard.modelData.kind === "wifi" ? qsTr("Wi-Fi")
                                            : connCard.modelData.kind === "wireguard" ? qsTr("VPN WireGuard") : qsTr("VPN")
                                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                        color: Theme.colors.textSecondary
                                    }
                                }
                                Text {
                                    text: netHelper.current.uuid === connCard.modelData.uuid ? qsTr("Modifier ▾") : qsTr("Modifier")
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.accentPrimary
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    if (netHelper.current.uuid === connCard.modelData.uuid) netHelper.closeCurrent()
                                    else netHelper.load(connCard.modelData.uuid)
                                }
                            }
                        }
                    }

                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: editCol.implicitHeight + Theme.spacing.lg * 2
                        visible: !!netHelper.current.uuid
                        elevated: true
                        ColumnLayout {
                            id: editCol
                            anchors.fill: parent
                            spacing: Theme.spacing.md

                            Text {
                                Layout.fillWidth: true
                                text: netHelper.current.name || ""
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleMediumSize; font.weight: Font.DemiBold
                                color: Theme.colors.textPrimary
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: (netHelper.current.liveAddress || "").length > 0
                                wrapMode: Text.Wrap
                                text: qsTr("Actuellement : %1 · passerelle %2 · DNS %3")
                                    .arg(netHelper.current.liveAddress || "—").arg(netHelper.current.liveGateway || "—")
                                    .arg(netHelper.current.liveDns || "—")
                                font.family: Theme.typography.familyMono; font.pixelSize: Theme.typography.captionSize
                                color: Theme.colors.textSecondary
                            }

                            RowLayout {
                                spacing: Theme.spacing.sm
                                AetherButton {
                                    text: qsTr("Se connecter")
                                    variant: AetherButton.Variant.Primary
                                    onClicked: netHelper.activate(netHelper.current.uuid)
                                }
                                AetherButton {
                                    text: qsTr("Se déconnecter")
                                    variant: AetherButton.Variant.Secondary
                                    onClicked: netHelper.deactivate(netHelper.current.uuid)
                                }
                                AetherButton {
                                    text: qsTr("Supprimer")
                                    variant: AetherButton.Variant.Ghost
                                    onClicked: confirmAction.confirm(qsTr("Supprimer cette connexion ?"),
                                        qsTr("Le profil « %1 » sera effacé de NetworkManager.").arg(netHelper.current.name),
                                        function() { netHelper.remove(netHelper.current.uuid) })
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: netPage.isVpn
                                wrapMode: Text.Wrap
                                text: qsTr("Les paramètres d'un VPN viennent de son fichier de configuration : importez-le de nouveau pour les modifier.")
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                color: Theme.colors.textSecondary
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                visible: !netPage.isVpn
                                spacing: Theme.spacing.md

                                Text {
                                    text: qsTr("Adresse IPv4")
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary
                                }
                                RowLayout {
                                    spacing: Theme.spacing.sm
                                    AetherButton {
                                        text: qsTr("Automatique (DHCP)")
                                        variant: netPage.fMethod4 === "auto" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                        onClicked: netPage.fMethod4 = "auto"
                                    }
                                    AetherButton {
                                        text: qsTr("Manuel (IP fixe)")
                                        variant: netPage.fMethod4 === "manual" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                        onClicked: netPage.fMethod4 = "manual"
                                    }
                                }

                                GridLayout {
                                    Layout.fillWidth: true
                                    visible: netPage.fMethod4 === "manual"
                                    columns: 2
                                    columnSpacing: Theme.spacing.md
                                    rowSpacing: Theme.spacing.sm
                                    Text { text: qsTr("Adresse"); color: Theme.colors.textSecondary; font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize }
                                    AetherTextField {
                                        Layout.fillWidth: true
                                        text: netPage.fAddress
                                        placeholderText: "192.168.1.50"
                                        inputMethodHints: Qt.ImhPreferNumbers
                                        onTextEdited: netPage.fAddress = text
                                    }
                                    Text { text: qsTr("Préfixe"); color: Theme.colors.textSecondary; font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize }
                                    AetherTextField {
                                        Layout.preferredWidth: 90
                                        text: netPage.fPrefix
                                        placeholderText: "24"
                                        inputMethodHints: Qt.ImhDigitsOnly
                                        onTextEdited: netPage.fPrefix = text
                                    }
                                    Text { text: qsTr("Passerelle"); color: Theme.colors.textSecondary; font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize }
                                    AetherTextField {
                                        Layout.fillWidth: true
                                        text: netPage.fGateway
                                        placeholderText: "192.168.1.1"
                                        inputMethodHints: Qt.ImhPreferNumbers
                                        onTextEdited: netPage.fGateway = text
                                    }
                                }

                                Text {
                                    text: qsTr("Serveurs DNS")
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary
                                }
                                AetherTextField {
                                    Layout.fillWidth: true
                                    text: netPage.fDns
                                    placeholderText: qsTr("1.1.1.1 9.9.9.9 (3 au plus, séparés par des espaces)")
                                    onTextEdited: netPage.fDns = text
                                }
                                AetherSwitch {
                                    text: qsTr("Ignorer les DNS fournis par le réseau (DHCP)")
                                    checked: netPage.fIgnoreAutoDns
                                    onToggled: netPage.fIgnoreAutoDns = checked
                                }

                                Text {
                                    text: qsTr("IPv6")
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary
                                }
                                RowLayout {
                                    spacing: Theme.spacing.sm
                                    AetherButton {
                                        text: qsTr("Automatique")
                                        variant: netPage.fMethod6 === "auto" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                        onClicked: netPage.fMethod6 = "auto"
                                    }
                                    AetherButton {
                                        text: qsTr("Désactivé")
                                        variant: netPage.fMethod6 === "disabled" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                        onClicked: netPage.fMethod6 = "disabled"
                                    }
                                }

                                AetherSwitch {
                                    text: qsTr("Se connecter automatiquement")
                                    checked: netPage.fAutoconnect
                                    onToggled: netPage.fAutoconnect = checked
                                }

                                RowLayout {
                                    spacing: Theme.spacing.sm
                                    AetherButton {
                                        text: qsTr("Appliquer")
                                        variant: AetherButton.Variant.Primary
                                        enabled: !netHelper.busy
                                        onClicked: netHelper.applyIp(netHelper.current.uuid, {
                                            method4: netPage.fMethod4, address: netPage.fAddress,
                                            prefix: parseInt(netPage.fPrefix), gateway: netPage.fGateway,
                                            dns: netPage.fDns, ignoreAutoDns: netPage.fIgnoreAutoDns,
                                            method6: netPage.fMethod6, autoconnect: netPage.fAutoconnect })
                                    }
                                    AetherButton {
                                        text: qsTr("Annuler")
                                        variant: AetherButton.Variant.Ghost
                                        onClicked: netPage.loadForm()
                                    }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    wrapMode: Text.Wrap
                                    text: qsTr("Appliquer reconnecte brièvement la connexion si elle est active.")
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textSecondary
                                }
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: Theme.spacing.sm
                        text: qsTr("Interfaces réseau")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleMediumSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }

                    Repeater {
                        model: sysInfo.networkInterfaces
                        delegate: AetherCard {
                            id: netCard
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 42
                            RowLayout {
                                anchors.fill: parent
                                Text {
                                    Layout.fillWidth: true
                                    text: netCard.modelData.name
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.Medium
                                    color: Theme.colors.textPrimary
                                }
                                Text {
                                    text: netCard.modelData.ip
                                    font.family: Theme.typography.familyMono; font.pixelSize: 11
                                    color: netCard.modelData.up ? Theme.colors.statusSuccess : Theme.colors.textSecondary
                                }
                            }
                        }
                    }
                }
            }
            // Page 4: Clavier & Raccourcis
            Flickable {
                visible: settingsWin.currentPage === 4
                anchors.fill: parent
                contentWidth: width
                contentHeight: kbdCol.implicitHeight + Theme.spacing.xl * 2
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Controls.ScrollBar.vertical: Controls.ScrollBar {}

                onVisibleChanged: if (visible) kbdHelper.refresh()

                ColumnLayout {
                    id: kbdCol
                    x: Theme.spacing.xl
                    y: Theme.spacing.xl
                    width: parent.width - Theme.spacing.xl * 2
                    spacing: Theme.spacing.md

                    Text {
                        text: qsTr("Clavier & Raccourcis")
                        font.family: Theme.typography.familyUi
                        font.pixelSize: Theme.typography.titleLargeSize
                        font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }

                    AetherCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: layoutCol.implicitHeight + Theme.spacing.lg * 2
                        ColumnLayout {
                            id: layoutCol
                            anchors.fill: parent
                            spacing: Theme.spacing.sm

                            Text {
                                text: qsTr("Disposition du clavier")
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                font.weight: Font.DemiBold
                                color: Theme.colors.textPrimary
                            }

                            Repeater {
                                model: kbdHelper.layouts
                                delegate: RowLayout {
                                    id: layoutRow
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: Theme.spacing.sm
                                    Text {
                                        Layout.fillWidth: true
                                        text: layoutRow.modelData.label
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.family: Theme.typography.familyUi
                                        font.pixelSize: Theme.typography.bodySize
                                        font.weight: layoutRow.modelData.active ? Font.DemiBold : Font.Normal
                                        color: Theme.colors.textPrimary
                                    }
                                    Text {
                                        text: layoutRow.modelData.id
                                        font.family: Theme.typography.familyMono
                                        font.pixelSize: 11
                                        color: Theme.colors.textSecondary
                                    }
                                    AetherButton {
                                        implicitHeight: 26
                                        text: layoutRow.modelData.active ? qsTr("Active") : qsTr("Utiliser")
                                        enabled: !layoutRow.modelData.active
                                        variant: layoutRow.modelData.active ? AetherButton.Variant.Ghost : AetherButton.Variant.Primary
                                        onClicked: kbdHelper.activate(layoutRow.modelData.index)
                                    }
                                    AetherButton {
                                        implicitHeight: 26
                                        text: qsTr("Retirer")
                                        visible: kbdHelper.layouts.length > 1
                                        variant: AetherButton.Variant.Ghost
                                        onClicked: kbdHelper.remove(layoutRow.modelData.index)
                                    }
                                }
                            }

                            AetherTextField {
                                id: layoutSearch
                                Layout.fillWidth: true
                                visible: kbdHelper.canAdd
                                placeholderText: qsTr("Ajouter une disposition : tapez une langue (allemand, dvorak, suisse…)")
                            }

                            Flow {
                                Layout.fillWidth: true
                                spacing: Theme.spacing.xs
                                visible: layoutSearch.text.trim().length > 0
                                Repeater {
                                    model: layoutSearch.text.trim().length > 0 ? kbdHelper.search(layoutSearch.text) : []
                                    delegate: AetherButton {
                                        id: addBtn
                                        required property var modelData
                                        implicitHeight: 28
                                        text: addBtn.modelData.label
                                        variant: AetherButton.Variant.Secondary
                                        onClicked: { kbdHelper.add(addBtn.modelData.id); layoutSearch.text = "" }
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: kbdHelper.message.length > 0
                                text: kbdHelper.message
                                wrapMode: Text.Wrap
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.captionSize
                                color: Theme.colors.textSecondary
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: Theme.spacing.sm
                        text: qsTr("Raccourcis principaux")
                        font.family: Theme.typography.familyUi
                        font.pixelSize: Theme.typography.titleMediumSize
                        font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }

                    Repeater {
                        model: [
                            { key: "Alt+F1 / Super+Espace / Super+R", desc: "Menu Démarrer Aether" },
                            { key: "Super+I", desc: "Panneau de contrôle et notifications" },
                            { key: "Super+W", desc: "Vue d'ensemble des fenêtres" },
                            { key: "Super+Tab", desc: "Toutes les fenêtres de tous les bureaux" },
                            { key: "Alt+Tab / Alt+Maj+Tab", desc: "Passer d'une fenêtre à l'autre" },
                            { key: "Super+Z", desc: "Dispositions multi-fenêtres (2, 3, 4 coins)" },
                            { key: "Super+Haut / Bas / Gauche / Droite", desc: "Maximiser, restaurer, caler à moitié d'écran" },
                            { key: "Super+Pg bas", desc: "Réduire la fenêtre" },
                            { key: "F11", desc: "Plein écran" },
                            { key: "Alt+F4", desc: "Fermer la fenêtre" },
                            { key: "Super+D", desc: "Afficher le bureau" },
                            { key: "Super+Ctrl+flèches", desc: "Changer de bureau virtuel" },
                            { key: "Super+Maj+Gauche / Droite", desc: "Envoyer la fenêtre sur un autre bureau" },
                            { key: "Super+Maj+T", desc: "Éditeur de tuiles KWin" },
                            { key: "Super+L", desc: "Verrouiller la session" },
                            { key: "Super+E", desc: "Gestionnaire de fichiers" },
                            { key: "Ctrl+Alt+T / Super+T", desc: "Terminal" },
                            { key: "Super+Maj+S / Impr. écran", desc: "Capture d'écran (Spectacle)" }
                        ]
                        delegate: AetherCard {
                            id: scCard
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 46
                            RowLayout {
                                anchors.fill: parent
                                Text {
                                    Layout.fillWidth: true
                                    text: scCard.modelData.desc
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.bodySize
                                    color: Theme.colors.textPrimary
                                }
                                Text {
                                    text: scCard.modelData.key
                                    font.family: Theme.typography.familyMono
                                    font.pixelSize: 11
                                    color: Theme.colors.accentPrimary
                                }
                            }
                        }
                    }
                }
            }

            // Page 5: À propos
            ColumnLayout {
                visible: settingsWin.currentPage === 5
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg

                Text {
                    text: qsTr("À propos d'Aether Desktop")
                    font.family: Theme.typography.familyUi
                    font.pixelSize: Theme.typography.titleLargeSize
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: aboutCol.implicitHeight + Theme.spacing.lg * 2
                    elevated: true
                    ColumnLayout {
                        id: aboutCol
                        anchors.fill: parent
                        spacing: Theme.spacing.sm

                        Repeater {
                            model: [
                                { k: "Environnement", v: "Aether Desktop 0.1.0 (Qt " + sysInfo.qtVersion + ")" },
                                { k: "Système d'exploitation", v: sysInfo.osName },
                                { k: "Noyau Linux", v: sysInfo.kernelVersion },
                                { k: "Processeur", v: sysInfo.cpuModel },
                                { k: "Mémoire vive", v: sysInfo.memoryTotal },
                                { k: "Plateforme graphique", v: sysInfo.sessionType }
                            ]
                            delegate: RowLayout {
                                id: infoRow
                                required property var modelData
                                Layout.fillWidth: true
                                Text {
                                    Layout.preferredWidth: 180
                                    text: infoRow.modelData.k
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.bodySize
                                    color: Theme.colors.textSecondary
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: infoRow.modelData.v
                                    font.family: Theme.typography.familyUi
                                    font.pixelSize: Theme.typography.bodySize
                                    font.weight: Font.Medium
                                    color: Theme.colors.textPrimary
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }

            // Page 6: Bluetooth
            ColumnLayout {
                visible: settingsWin.currentPage === 6
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Bluetooth")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        visible: trayBackend.bluetoothAvailable && trayBackend.bluetoothEnabled
                        text: trayBackend.bluetoothScanning ? qsTr("Recherche…") : qsTr("Rechercher des appareils")
                        variant: AetherButton.Variant.Primary
                        onClicked: trayBackend.scanBluetooth()
                    }
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: btSetCol.implicitHeight + Theme.spacing.md * 2
                    ColumnLayout {
                        id: btSetCol
                        anchors.fill: parent
                        spacing: Theme.spacing.xs
                        Text {
                            text: !trayBackend.bluetoothAvailable
                                ? qsTr("Aucun contrôleur Bluetooth détecté")
                                : (trayBackend.bluetoothEnabled ? qsTr("Bluetooth activé") : qsTr("Bluetooth désactivé"))
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                        AetherSwitch {
                            visible: trayBackend.bluetoothAvailable
                            text: qsTr("Activer le Bluetooth")
                            checked: trayBackend.bluetoothEnabled
                            onToggled: trayBackend.setBluetoothEnabled(checked)
                        }
                    }
                }

                ListView {
                    visible: trayBackend.bluetoothAvailable && trayBackend.bluetoothEnabled
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: trayBackend.bluetoothDevices
                    delegate: AetherCard {
                        id: btItem
                        required property var modelData
                        width: ListView.view.width
                        height: 50
                        elevated: btItem.modelData.connected
                        RowLayout {
                            anchors.fill: parent
                            spacing: Theme.spacing.sm
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    text: btItem.modelData.name
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                    font.weight: btItem.modelData.connected ? Font.Bold : Font.Normal
                                    color: btItem.modelData.connected ? Theme.colors.accentPrimary : Theme.colors.textPrimary
                                }
                                Text {
                                    text: btItem.modelData.connected ? qsTr("Connecté") : btItem.modelData.mac
                                    font.family: Theme.typography.familyMono; font.pixelSize: 10
                                    color: Theme.colors.textSecondary
                                }
                            }
                            AetherButton {
                                implicitHeight: 28
                                text: btItem.modelData.connected ? qsTr("Déconnecter") : qsTr("Connecter")
                                variant: btItem.modelData.connected ? AetherButton.Variant.Secondary : AetherButton.Variant.Primary
                                onClicked: trayBackend.toggleBluetoothDevice(btItem.modelData.mac, btItem.modelData.connected)
                            }
                        }
                    }
                }
                Item { Layout.fillHeight: true; visible: !trayBackend.bluetoothAvailable || !trayBackend.bluetoothEnabled }
            }

            // Page 7: Son (Sorties & Entrées)
            ColumnLayout {
                visible: settingsWin.currentPage === 7
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Son — Sorties & Entrées (PipeWire)")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        text: qsTr("Actualiser")
                        variant: AetherButton.Variant.Secondary
                        onClicked: trayBackend.refreshAudio()
                    }
                }

                Text {
                    text: qsTr("Périphériques de sortie (Haut-parleurs / Casques)")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleMediumSize; font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: trayBackend.audioSinks
                    delegate: AetherCard {
                        id: sSinkCard
                        required property var modelData
                        width: ListView.view.width
                        height: 76
                        elevated: sSinkCard.modelData.isDefault
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                AetherButton {
                                    implicitHeight: 24
                                    text: sSinkCard.modelData.isDefault ? qsTr("● Par défaut") : qsTr("○ Choisir")
                                    variant: sSinkCard.modelData.isDefault ? AetherButton.Variant.Primary : AetherButton.Variant.Ghost
                                    onClicked: trayBackend.setDefaultAudioDevice(sSinkCard.modelData.id)
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: sSinkCard.modelData.name
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                    color: Theme.colors.textPrimary; elide: Text.ElideRight
                                }
                                AetherButton {
                                    implicitHeight: 24
                                    text: sSinkCard.modelData.muted ? qsTr("Muet") : (sSinkCard.modelData.volume + "%")
                                    variant: AetherButton.Variant.Secondary
                                    onClicked: trayBackend.toggleDeviceMute(sSinkCard.modelData.id)
                                }
                            }
                            Controls.Slider {
                                Layout.fillWidth: true
                                from: 0; to: 100; stepSize: 5
                                value: Math.min(100, sSinkCard.modelData.volume)
                                onMoved: trayBackend.setDeviceVolume(sSinkCard.modelData.id, Math.round(value))
                            }
                        }
                    }
                }

                Text {
                    text: qsTr("Périphériques d'entrée (Microphones)")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleMediumSize; font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(200, Math.max(82, count * 80))
                    clip: true
                    spacing: Theme.spacing.xs
                    model: trayBackend.audioSources
                    delegate: AetherCard {
                        id: sSrcCard
                        required property var modelData
                        width: ListView.view.width
                        height: 76
                        elevated: sSrcCard.modelData.isDefault
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                AetherButton {
                                    implicitHeight: 24
                                    text: sSrcCard.modelData.isDefault ? qsTr("● Par défaut") : qsTr("○ Choisir")
                                    variant: sSrcCard.modelData.isDefault ? AetherButton.Variant.Primary : AetherButton.Variant.Ghost
                                    onClicked: trayBackend.setDefaultAudioDevice(sSrcCard.modelData.id)
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: sSrcCard.modelData.name
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                    color: Theme.colors.textPrimary; elide: Text.ElideRight
                                }
                                AetherButton {
                                    implicitHeight: 24
                                    text: sSrcCard.modelData.muted ? qsTr("Muet") : (sSrcCard.modelData.volume + "%")
                                    variant: AetherButton.Variant.Secondary
                                    onClicked: trayBackend.toggleDeviceMute(sSrcCard.modelData.id)
                                }
                            }
                            Controls.Slider {
                                Layout.fillWidth: true
                                from: 0; to: 100; stepSize: 5
                                value: Math.min(100, sSrcCard.modelData.volume)
                                onMoved: trayBackend.setDeviceVolume(sSrcCard.modelData.id, Math.round(value))
                            }
                        }
                    }
                }
            }

            // Page 8: Alimentation & Session
            ColumnLayout {
                visible: settingsWin.currentPage === 8
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg

                Text {
                    text: qsTr("Alimentation & Session")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: ppCol.implicitHeight + Theme.spacing.lg * 2
                    elevated: true
                    ColumnLayout {
                        id: ppCol
                        anchors.fill: parent
                        spacing: Theme.spacing.sm

                        Text {
                            text: qsTr("Profil d'énergie (PowerProfiles / tuned)")
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                        Text {
                            text: qsTr("Ajuste l'équilibre entre performances CPU/GPU et consommation électrique.")
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                            color: Theme.colors.textSecondary
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.sm
                            AetherButton {
                                Layout.fillWidth: true
                                text: qsTr("Économie d'énergie")
                                variant: sysInfo.powerProfile === "power-saver" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: sysInfo.setPowerProfile("power-saver")
                            }
                            AetherButton {
                                Layout.fillWidth: true
                                text: qsTr("Équilibré")
                                variant: sysInfo.powerProfile === "balanced" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: sysInfo.setPowerProfile("balanced")
                            }
                            AetherButton {
                                Layout.fillWidth: true
                                text: qsTr("Performances")
                                variant: sysInfo.powerProfile === "performance" ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                onClicked: sysInfo.setPowerProfile("performance")
                            }
                        }
                    }
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: pwrCol.implicitHeight + Theme.spacing.lg * 2
                    ColumnLayout {
                        id: pwrCol
                        anchors.fill: parent
                        spacing: Theme.spacing.md

                        Text {
                            text: qsTr("Actions de session")
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.sm
                            AetherButton { text: qsTr("Verrouiller l'écran"); variant: AetherButton.Variant.Secondary; onClicked: AppLauncher.lockSession() }
                            AetherButton {
                                text: qsTr("Fermer la session")
                                variant: AetherButton.Variant.Secondary
                                onClicked: confirmAction.confirm(qsTr("Fermer la session ?"), qsTr("Toutes les applications ouvertes seront fermées."), function() { AppLauncher.logoutSession() })
                            }
                            AetherButton {
                                text: qsTr("Redémarrer")
                                variant: AetherButton.Variant.Secondary
                                onClicked: confirmAction.confirm(qsTr("Redémarrer ?"), qsTr("Les applications ouvertes seront fermées."), function() { AppLauncher.rebootSystem() })
                            }
                            AetherButton {
                                text: qsTr("Éteindre")
                                variant: AetherButton.Variant.Danger
                                onClicked: confirmAction.confirm(qsTr("Éteindre ?"), qsTr("Les applications ouvertes seront fermées."), function() { AppLauncher.powerOffSystem() })
                            }
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }

            // Page 9: Notifications
            ColumnLayout {
                visible: settingsWin.currentPage === 9
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Notifications (%1)").arg(trayBackend.notificationCount)
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        visible: trayBackend.notificationCount > 0
                        text: qsTr("Tout effacer")
                        variant: AetherButton.Variant.Danger
                        onClicked: trayBackend.clearNotifications()
                    }
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 54
                    RowLayout {
                        anchors.fill: parent
                        AetherSwitch {
                            text: qsTr("Mode Ne pas déranger")
                            checked: trayBackend.doNotDisturb
                            onToggled: trayBackend.doNotDisturb = checked
                        }
                    }
                }

                Text {
                    visible: trayBackend.notificationCount === 0
                    Layout.fillWidth: true
                    Layout.topMargin: Theme.spacing.lg
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Aucune notification en attente")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                    color: Theme.colors.textSecondary
                }

                ListView {
                    visible: trayBackend.notificationCount > 0
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: trayBackend.notifications
                    delegate: AetherCard {
                        id: sNotifCard
                        required property var modelData
                        width: ListView.view.width
                        height: 58
                        elevated: true
                        RowLayout {
                            anchors.fill: parent
                            spacing: Theme.spacing.sm
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    Layout.fillWidth: true
                                    text: sNotifCard.modelData.appName + (sNotifCard.modelData.summary.length > 0 ? (" — " + sNotifCard.modelData.summary) : "")
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary; elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: (sNotifCard.modelData.body || "") + " (" + (sNotifCard.modelData.time || "") + ")"
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textSecondary; elide: Text.ElideRight
                                }
                            }
                            AetherButton {
                                implicitHeight: 26
                                text: "✕"
                                variant: AetherButton.Variant.Ghost
                                onClicked: trayBackend.dismissNotification(sNotifCard.modelData.id)
                            }
                        }
                    }
                }
                Item { Layout.fillHeight: true; visible: trayBackend.notificationCount === 0 }
            }

            // Page 10: Applications installées & épinglage
            ColumnLayout {
                visible: settingsWin.currentPage === 10
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                Text {
                    text: qsTr("Applications installées")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                AetherTextField {
                    Layout.fillWidth: true
                    placeholderText: qsTr("Filtrer les applications…")
                    text: settingsWin.appSearch
                    onTextChanged: {
                        settingsWin.appSearch = text
                        appModel.filterText = text
                    }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: appModel
                    delegate: AetherCard {
                        id: appRow
                        required property int index
                        required property string appId
                        required property string name
                        required property string iconName
                        required property string execCommand

                        readonly property bool pinned: AetherSettings.pinnedApps.some(function(a) { return a.id === appRow.appId })

                        width: ListView.view.width
                        height: 52
                        RowLayout {
                            anchors.fill: parent
                            spacing: Theme.spacing.sm
                            Image {
                                Layout.preferredWidth: 28; Layout.preferredHeight: 28; sourceSize: Qt.size(28, 28)
                                source: appRow.iconName.length > 0 ? ("image://theme/" + appRow.iconName) : "image://theme/application-x-executable"
                                fillMode: Image.PreserveAspectFit; smooth: true
                            }
                            Text {
                                Layout.fillWidth: true
                                text: appRow.name
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textPrimary; elide: Text.ElideRight
                            }
                            AetherButton {
                                implicitHeight: 28
                                text: appRow.pinned ? qsTr("Désépingler") : qsTr("Épingler au dock")
                                variant: appRow.pinned ? AetherButton.Variant.Secondary : AetherButton.Variant.Primary
                                onClicked: {
                                    if (appRow.pinned) {
                                        AetherSettings.unpinApp(appRow.appId)
                                    } else {
                                        var exe = appRow.execCommand.split(" ")[0]
                                        AetherSettings.pinApp(appRow.appId, appRow.name, appRow.iconName, [exe])
                                    }
                                }
                            }
                            AetherButton {
                                implicitHeight: 28
                                text: qsTr("Ouvrir")
                                variant: AetherButton.Variant.Ghost
                                onClicked: appModel.launchIndex(appRow.index)
                            }
                        }
                    }
                }
            }

            // Page 11: Date, Heure & Région
            ColumnLayout {
                visible: settingsWin.currentPage === 11
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg

                Text {
                    text: qsTr("Date, Heure & Région")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: dtCol.implicitHeight + Theme.spacing.lg * 2
                    elevated: true
                    ColumnLayout {
                        id: dtCol
                        anchors.fill: parent
                        spacing: Theme.spacing.sm
                        Text {
                            text: settingsWin.timeNow
                            font.family: Theme.typography.familyUi; font.pixelSize: 32; font.weight: Font.Light
                            color: Theme.colors.textPrimary
                        }
                        Text {
                            text: settingsWin.dateNow
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                            color: Theme.colors.textSecondary
                        }
                        Text {
                            text: qsTr("Langue et formats : %1 (%2) · %3")
                                .arg(sysInfo.languageLabel).arg(sysInfo.localeName)
                                .arg(sysInfo.uses24Hour ? qsTr("format 24 heures") : qsTr("format 12 heures"))
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                            color: Theme.colors.textSecondary
                        }
                        Text {
                            text: qsTr("Fuseau horaire : %1").arg(sysInfo.timeZoneLabel)
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                            color: Theme.colors.textSecondary
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }

            // Page 12: Souris & Pavé tactile
            ColumnLayout {
                visible: settingsWin.currentPage === 12
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg

                Text {
                    text: qsTr("Souris & Pavé tactile")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: inputCol.implicitHeight + Theme.spacing.lg * 2
                    elevated: true
                    ColumnLayout {
                        id: inputCol
                        anchors.fill: parent
                        spacing: Theme.spacing.md

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Vitesse du pointeur (%1)").arg(Math.round(ptrSpeedSlider.value * 100) + "%")
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.Medium
                                color: Theme.colors.textPrimary
                            }
                            AetherButton {
                                implicitHeight: 26
                                text: qsTr("Réinitialiser")
                                variant: AetherButton.Variant.Ghost
                                onClicked: sysInfo.applyInputSettings(0.0, false, false, false, true)
                            }
                        }

                        Controls.Slider {
                            id: ptrSpeedSlider
                            Layout.fillWidth: true
                            from: -1.0
                            to: 1.0
                            stepSize: 0.05
                            value: sysInfo.pointerSpeed
                            onMoved: sysInfo.applyInputSettings(value, sysInfo.pointerFlatProfile, sysInfo.naturalScroll, sysInfo.leftHanded, sysInfo.touchpadTapToClick)
                        }

                        AetherSwitch {
                            text: qsTr("Profil d'accélération plat (sans accélération — idéal jeu/précision)")
                            checked: sysInfo.pointerFlatProfile
                            onToggled: sysInfo.applyInputSettings(sysInfo.pointerSpeed, checked, sysInfo.naturalScroll, sysInfo.leftHanded, sysInfo.touchpadTapToClick)
                        }

                        AetherSwitch {
                            text: qsTr("Défilement naturel (inversé)")
                            checked: sysInfo.naturalScroll
                            onToggled: sysInfo.applyInputSettings(sysInfo.pointerSpeed, sysInfo.pointerFlatProfile, checked, sysInfo.leftHanded, sysInfo.touchpadTapToClick)
                        }

                        AetherSwitch {
                            text: qsTr("Mode gaucher (inverser les boutons gauche et droit)")
                            checked: sysInfo.leftHanded
                            onToggled: sysInfo.applyInputSettings(sysInfo.pointerSpeed, sysInfo.pointerFlatProfile, sysInfo.naturalScroll, checked, sysInfo.touchpadTapToClick)
                        }

                        AetherSwitch {
                            visible: sysInfo.hasTouchpad
                            text: qsTr("Pavé tactile : toucher pour cliquer")
                            checked: sysInfo.touchpadTapToClick
                            onToggled: sysInfo.applyInputSettings(sysInfo.pointerSpeed, sysInfo.pointerFlatProfile, sysInfo.naturalScroll, sysInfo.leftHanded, checked)
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }

            // Page 13: Démarrage automatique (Autostart)
            ColumnLayout {
                visible: settingsWin.currentPage === 13
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Démarrage automatique")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        text: qsTr("Actualiser")
                        variant: AetherButton.Variant.Secondary
                        onClicked: sysInfo.refreshAutostart()
                    }
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: addAutoRow.implicitHeight + Theme.spacing.md * 2
                    RowLayout {
                        id: addAutoRow
                        anchors.fill: parent
                        spacing: Theme.spacing.sm
                        AetherTextField {
                            id: autostartAddField
                            Layout.fillWidth: true
                            placeholderText: qsTr("Ajouter par identifiant .desktop (ex. steam, org.kde.konsole)…")
                        }
                        AetherButton {
                            text: qsTr("Ajouter")
                            variant: AetherButton.Variant.Primary
                            enabled: autostartAddField.text.trim().length > 0
                            onClicked: {
                                if (sysInfo.addAutostartApp(autostartAddField.text.trim())) {
                                    autostartAddField.text = ""
                                }
                            }
                        }
                    }
                }

                Text {
                    visible: sysInfo.autostartApps.length === 0
                    text: qsTr("Aucune application configurée dans ~/.config/autostart.")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                    color: Theme.colors.textSecondary
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: sysInfo.autostartApps
                    delegate: AetherCard {
                        id: autoCard
                        required property var modelData
                        width: ListView.view.width
                        height: 60
                        elevated: true
                        RowLayout {
                            anchors.fill: parent
                            spacing: Theme.spacing.sm
                            Image {
                                Layout.preferredWidth: 28
                                Layout.preferredHeight: 28
                                sourceSize: Qt.size(32, 32)
                                source: "image://theme/" + autoCard.modelData.icon
                                fillMode: Image.PreserveAspectFit
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    text: autoCard.modelData.name
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.Medium
                                    color: Theme.colors.textPrimary
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: autoCard.modelData.fileName
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textSecondary
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                            AetherSwitch {
                                checked: autoCard.modelData.enabled
                                onToggled: sysInfo.setAutostartEnabled(autoCard.modelData.fileName, checked)
                            }
                            AetherButton {
                                implicitWidth: 28; implicitHeight: 28
                                text: "✕"
                                variant: AetherButton.Variant.Ghost
                                onClicked: sysInfo.removeAutostartApp(autoCard.modelData.fileName)
                            }
                        }
                    }
                }
            }

            // Page 14: Applications par défaut: one line per kind of file, from what is installed
            Flickable {
                visible: settingsWin.currentPage === 14
                anchors.fill: parent
                contentWidth: width
                // Read when the page is shown (also when the window is opened on it), not at startup.
                onVisibleChanged: if (visible) sysInfo.refreshDefaultApps()
                Component.onCompleted: if (visible) sysInfo.refreshDefaultApps()
                contentHeight: defAppsCol.implicitHeight + Theme.spacing.xl * 2
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Controls.ScrollBar.vertical: Controls.ScrollBar {}

                ColumnLayout {
                    id: defAppsCol
                    x: Theme.spacing.xl
                    y: Theme.spacing.xl
                    width: parent.width - Theme.spacing.xl * 2
                    spacing: Theme.spacing.md

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Applications par défaut")
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                        AetherButton {
                            text: qsTr("Actualiser")
                            variant: AetherButton.Variant.Secondary
                            onClicked: sysInfo.refreshDefaultApps()
                        }
                    }

                    Repeater {
                        model: sysInfo.defaultAppRoles
                        delegate: AetherCard {
                            id: roleCard
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: roleCol.implicitHeight + Theme.spacing.md * 2
                            ColumnLayout {
                                id: roleCol
                                anchors.fill: parent
                                spacing: Theme.spacing.sm
                                Text {
                                    text: roleCard.modelData.label
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary
                                }
                                Flow {
                                    Layout.fillWidth: true
                                    spacing: Theme.spacing.xs
                                    Repeater {
                                        model: roleCard.modelData.candidates
                                        delegate: AetherButton {
                                            id: appBtn
                                            required property var modelData
                                            implicitHeight: 28
                                            text: appBtn.modelData.name
                                            variant: roleCard.modelData.current === appBtn.modelData.id
                                                ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                            onClicked: sysInfo.setDefaultApp(roleCard.modelData.mime, appBtn.modelData.id)
                                        }
                                    }
                                }
                                Text {
                                    visible: roleCard.modelData.candidates.length === 0
                                    text: qsTr("Aucune application installée pour ce type de fichier.")
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textSecondary
                                }
                            }
                        }
                    }
                }
            }

            // Page 15: Utilisateurs & Sécurité
            ColumnLayout {
                visible: settingsWin.currentPage === 15
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Utilisateurs & Sécurité")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        text: qsTr("Actualiser")
                        variant: AetherButton.Variant.Secondary
                        onClicked: sysInfo.refreshSecurityInfo()
                    }
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: secCol.implicitHeight + Theme.spacing.lg * 2
                    elevated: true
                    ColumnLayout {
                        id: secCol
                        anchors.fill: parent
                        spacing: Theme.spacing.sm

                        Text {
                            text: qsTr("Compte actif : %1").arg(sysInfo.currentUser)
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                        Text {
                            text: qsTr("Shell utilisateur : %1").arg(sysInfo.userShell)
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                            color: Theme.colors.textSecondary
                        }
                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.colors.borderSubtle }
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                Layout.fillWidth: true
                                text: qsTr("SELinux (isolation système Fedora)")
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textPrimary
                            }
                            Text {
                                text: sysInfo.selinuxStatus
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                color: sysInfo.selinuxStatus === "Enforcing" ? Theme.colors.statusSuccess : Theme.colors.statusWarning
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Pare-feu (firewalld)")
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textPrimary
                            }
                            Text {
                                text: sysInfo.firewallStatus
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                color: sysInfo.firewallStatus.indexOf("Actif") === 0 ? Theme.colors.statusSuccess : Theme.colors.statusWarning
                            }
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }

            // Page 16: Stockage & Disques
            ColumnLayout {
                visible: settingsWin.currentPage === 16
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Stockage & Disques")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.DemiBold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        text: qsTr("Actualiser")
                        variant: AetherButton.Variant.Secondary
                        onClicked: sysInfo.refreshStorage()
                    }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.sm
                    model: sysInfo.storageVolumes
                    delegate: AetherCard {
                        id: volCard
                        required property var modelData
                        width: ListView.view.width
                        height: 86
                        elevated: true
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: Theme.spacing.xs
                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    Layout.fillWidth: true
                                    text: volCard.modelData.name + " (" + volCard.modelData.mountPoint + ")"
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: volCard.modelData.fsType.toUpperCase()
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                    color: Theme.colors.textSecondary
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 8
                                radius: Theme.radius.pill
                                color: Theme.colors.bgSurface
                                Rectangle {
                                    width: parent.width * volCard.modelData.usedRatio
                                    height: parent.height
                                    radius: Theme.radius.pill
                                    color: volCard.modelData.usedRatio > 0.85 ? Theme.colors.statusDanger
                                         : (volCard.modelData.usedRatio > 0.70 ? Theme.colors.statusWarning : Theme.colors.accentPrimary)
                                }
                            }
                            Text {
                                text: qsTr("%1 utilisés sur %2 · %3 disponibles")
                                    .arg(volCard.modelData.usedLabel)
                                    .arg(volCard.modelData.totalLabel)
                                    .arg(volCard.modelData.freeLabel)
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                color: Theme.colors.textSecondary
                            }
                        }
                    }
                }
            }
        }
    }
}
