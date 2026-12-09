pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Effects
import QtQuick.Layouts
import Aether.DesignSystem
import Aether.Components

Window {
    id: storeWin

    width: 1140
    height: 740
    minimumWidth: 860
    minimumHeight: 560
    visible: true
    title: qsTr("App Store Aether")
    color: "transparent"

    // 0=Découvrir, 4=Créer, 5=Travailler, 6=Jouer, 7=Internet, 1=Installées, 2=Mises à jour, 3=Dépôts
    property int currentTab: 0
    property var selectedApp: null
    property string lastQuery: ""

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

    component AppBadgeIcon : Rectangle {
        id: badgeIcon
        required property string iconName
        required property string appTitle
        property color accentColor: Theme.colors.accentPrimary
        property int boxSize: 52

        implicitWidth: boxSize
        implicitHeight: boxSize
        radius: Math.round(boxSize * 0.24)
        color: Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.20)
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.14)

        Image {
            id: appImg
            anchors.centerIn: parent
            width: Math.round(badgeIcon.boxSize * 0.72)
            height: Math.round(badgeIcon.boxSize * 0.72)
            sourceSize: Qt.size(64, 64)
            source: badgeIcon.iconName.length > 0 ? ("image://theme/" + badgeIcon.iconName) : ""
            fillMode: Image.PreserveAspectFit
            smooth: true
        }

        Text {
            visible: appImg.status !== Image.Ready
            anchors.centerIn: parent
            text: badgeIcon.appTitle.length > 0 ? badgeIcon.appTitle.charAt(0).toUpperCase() : "A"
            font.family: Theme.typography.familyUi
            font.pixelSize: Math.round(badgeIcon.boxSize * 0.42)
            font.weight: Font.Bold
            color: badgeIcon.accentColor
        }
    }

    StoreBackend {
        id: store
        Component.onCompleted: {
            store.refreshInstalled()
            store.refreshRepos()
        }
    }

    function isAppInstalled(appId, name, iconOrCmd) {
        // Bind to store.installedList.length so QML re-evaluates when installedList updates
        var _trigger = store.installedList.length
        return store.isInstalledApp(appId || "", name || "", iconOrCmd || "")
    }

    readonly property var catalogApps: [
        // Créer
        { name: "Blender", category: "Créer", desc: "Modélisation 3D, sculpture, animation et rendu GPU Cycles.", id: "org.blender.Blender", icon: "blender", source: "Flatpak", accent: "#F97316", rating: "4.9" },
        { name: "GIMP", category: "Créer", desc: "Retouche photo professionnelle, calques et composition graphique.", id: "org.gimp.GIMP", icon: "gimp", source: "Flatpak", accent: "#6366F1", rating: "4.7" },
        { name: "OBS Studio", category: "Créer", desc: "Capture vidéo haute performance et streaming natif Wayland.", id: "com.obsproject.Studio", icon: "com.obsproject.Studio", source: "Flatpak", accent: "#3B82F6", rating: "4.9" },
        { name: "Kdenlive", category: "Créer", desc: "Montage vidéo multipiste avec effets GPU et titres animés.", id: "org.kde.kdenlive", icon: "kdenlive", source: "Flatpak", accent: "#0EA5E9", rating: "4.8" },
        { name: "Krita", category: "Créer", desc: "Illustration numérique, peinture et bande dessinée.", id: "org.kde.krita", icon: "krita", source: "Flatpak", accent: "#EC4899", rating: "4.9" },
        { name: "Inkscape", category: "Créer", desc: "Dessin vectoriel SVG de précision et design d'icônes.", id: "org.inkscape.Inkscape", icon: "inkscape", source: "Flatpak", accent: "#8B5CF6", rating: "4.7" },
        // Travailler
        { name: "LibreOffice", category: "Travailler", desc: "Suite bureautique complète : texte, tableur et présentations.", id: "org.libreoffice.LibreOffice", icon: "libreoffice-startcenter", source: "Flatpak", accent: "#22C55E", rating: "4.6" },
        { name: "Obsidian", category: "Travailler", desc: "Base de connaissances Markdown locale reliée par graphes.", id: "md.obsidian.Obsidian", icon: "md.obsidian.Obsidian", source: "Flatpak", accent: "#A855F7", rating: "4.9" },
        { name: "Thunderbird", category: "Travailler", desc: "Messagerie, calendrier et carnet d'adresses chiffrés.", id: "org.mozilla.Thunderbird", icon: "thunderbird", source: "Flatpak", accent: "#2563EB", rating: "4.6" },
        { name: "Bitwarden", category: "Travailler", desc: "Gestionnaire de mots de passe open source sécurisé.", id: "com.bitwarden.desktop", icon: "com.bitwarden.desktop", source: "Flatpak", accent: "#1D4ED8", rating: "4.9" },
        // Jouer
        { name: "Steam", category: "Jouer", desc: "Catalogue de jeux PC, Proton et Remote Play.", id: "com.valvesoftware.Steam", icon: "steam", source: "Flatpak", accent: "#1E40AF", rating: "4.8" },
        { name: "Heroic Games", category: "Jouer", desc: "Lanceur unifié Epic Games, GOG et Amazon Games sous Linux.", id: "com.heroicgameslauncher.hgl", icon: "com.heroicgameslauncher.hgl", source: "Flatpak", accent: "#0284C7", rating: "4.8" },
        { name: "Bottles", category: "Jouer", desc: "Exécutez facilement des logiciels et jeux Windows via Wine.", id: "com.usebottles.bottles", icon: "com.usebottles.bottles", source: "Flatpak", accent: "#EF4444", rating: "4.7" },
        { name: "Prism Launcher", category: "Jouer", desc: "Lanceur Minecraft rapide avec gestionnaire de mods intégré.", id: "org.prismlauncher.PrismLauncher", icon: "org.prismlauncher.PrismLauncher", source: "Flatpak", accent: "#10B981", rating: "4.9" },
        // Internet & Social
        { name: "Zen Browser", category: "Internet", desc: "Navigateur moderne ultra-rapide axé sur la confidentialité.", id: "app.zen_browser.zen", icon: "app.zen_browser.zen", source: "Flatpak", accent: "#F59E0B", rating: "4.9" },
        { name: "Vesktop", category: "Internet", desc: "Client Discord optimisé pour Wayland avec Vencord intégré.", id: "dev.vencord.Vesktop", icon: "dev.vencord.Vesktop", source: "Flatpak", accent: "#5865F2", rating: "4.9" },
        { name: "Firefox", category: "Internet", desc: "Navigateur libre, rapide et respectueux de la vie privée.", id: "org.mozilla.firefox", icon: "firefox", source: "Flatpak", accent: "#EA580C", rating: "4.8" },
        { name: "Telegram", category: "Internet", desc: "Messagerie instantanée rapide et synchronisée.", id: "org.telegram.desktop", icon: "telegram", source: "Flatpak", accent: "#0EA5E9", rating: "4.8" },
        { name: "VLC", category: "Internet", desc: "Lecteur multimédia universel audio & vidéo HDR.", id: "org.videolan.VLC", icon: "vlc", source: "Flatpak", accent: "#EAB308", rating: "4.9" }
    ]

    function appsForCategory(catName) {
        var res = []
        for (var i = 0; i < catalogApps.length; ++i) {
            if (catalogApps[i].category === catName) res.push(catalogApps[i])
        }
        return res
    }

    GlassBlur {
        targetWindow: storeWin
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

        // 1. Mac App Store Left Sidebar
        Rectangle {
            Layout.fillHeight: true
            implicitWidth: 235
            color: Qt.rgba(0, 0, 0, Theme.isDark ? 0.26 : 0.06)

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacing.md
                spacing: Theme.spacing.sm

                RowLayout {
                    spacing: Theme.spacing.sm
                    Layout.leftMargin: Theme.spacing.xs
                    Rectangle {
                        implicitWidth: 28; implicitHeight: 28; radius: Theme.radius.sm
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: Theme.colors.accentPrimary }
                            GradientStop { position: 1.0; color: Theme.colors.accentHover }
                        }
                        Text {
                            anchors.centerIn: parent
                            text: "A"
                            font.family: Theme.typography.familyUi; font.pixelSize: 15; font.weight: Font.Bold
                            color: Theme.colors.textOnAccent
                        }
                    }
                    Text {
                        text: qsTr("App Store")
                        font.family: Theme.typography.familyUi
                        font.pixelSize: Theme.typography.titleLargeSize
                        font.weight: Font.Bold
                        color: Theme.colors.textPrimary
                    }
                }

                AetherTextField {
                    id: searchBox
                    Layout.fillWidth: true
                    placeholderText: qsTr("Rechercher (Flatpak, DNF)…")
                    onAccepted: {
                        storeWin.selectedApp = null
                        storeWin.lastQuery = text
                        storeWin.currentTab = 0
                        store.searchApps(text)
                    }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 2
                    model: [
                        { idx: 0, icon: "applications-featured-symbolic", label: "Découvrir", badge: 0 },
                        { idx: 4, icon: "applications-graphics-symbolic", label: "Créer", badge: 0 },
                        { idx: 5, icon: "applications-office-symbolic", label: "Travailler", badge: 0 },
                        { idx: 6, icon: "applications-games-symbolic", label: "Jouer", badge: 0 },
                        { idx: 7, icon: "applications-internet-symbolic", label: "Internet & Social", badge: 0 },
                        { idx: 1, icon: "view-app-grid-symbolic", label: "Installées", badge: store.installedList.length },
                        { idx: 2, icon: "software-update-available-symbolic", label: "Mises à jour", badge: store.updatesList.length },
                        { idx: 3, icon: "folder-remote-symbolic", label: "Dépôts", badge: store.reposList.length }
                    ]

                    delegate: Rectangle {
                        id: navItem
                        required property var modelData
                        width: ListView.view.width
                        height: 38
                        radius: Theme.radius.sm
                        color: storeWin.currentTab === modelData.idx
                            ? Theme.colors.accentPrimary
                            : (navMouse.containsMouse ? Theme.colors.bgHover : "transparent")

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacing.sm
                            anchors.rightMargin: Theme.spacing.sm
                            spacing: Theme.spacing.sm

                            SidebarIcon {
                                iconName: navItem.modelData.icon
                                iconSize: 16
                                tintColor: storeWin.currentTab === navItem.modelData.idx ? Theme.colors.textOnAccent : Theme.colors.textPrimary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: navItem.modelData.label
                                font.family: Theme.typography.familyUi
                                font.pixelSize: Theme.typography.bodySize
                                font.weight: storeWin.currentTab === navItem.modelData.idx ? Font.DemiBold : Font.Normal
                                color: storeWin.currentTab === navItem.modelData.idx ? Theme.colors.textOnAccent : Theme.colors.textPrimary
                                elide: Text.ElideRight
                            }

                            Rectangle {
                                visible: navItem.modelData.badge > 0
                                implicitWidth: Math.max(22, navBadgeTxt.implicitWidth + 8)
                                implicitHeight: 18
                                radius: Theme.radius.pill
                                color: storeWin.currentTab === navItem.modelData.idx ? Qt.rgba(1, 1, 1, 0.25) : Qt.rgba(1, 1, 1, 0.12)
                                Text {
                                    id: navBadgeTxt
                                    anchors.centerIn: parent
                                    text: navItem.modelData.badge
                                    font.family: Theme.typography.familyUi; font.pixelSize: 10; font.weight: Font.Bold
                                    color: storeWin.currentTab === navItem.modelData.idx ? Theme.colors.textOnAccent : Theme.colors.textPrimary
                                }
                            }
                        }

                        MouseArea {
                            id: navMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                storeWin.selectedApp = null
                                storeWin.currentTab = navItem.modelData.idx
                                if (navItem.modelData.idx === 1) store.refreshInstalled()
                                if (navItem.modelData.idx === 2) store.refreshUpdates()
                                if (navItem.modelData.idx === 3) store.refreshRepos()
                            }
                        }
                    }
                }

                // Live activity status pill
                AetherCard {
                    visible: store.busy || store.statusMessage.length > 0
                    Layout.fillWidth: true
                    Layout.preferredHeight: statusTxt.implicitHeight + Theme.spacing.sm * 2
                    Text {
                        id: statusTxt
                        anchors.fill: parent
                        text: store.busy ? ("⏳ " + store.statusMessage) : store.statusMessage
                        font.family: Theme.typography.familyUi; font.pixelSize: 11
                        color: store.busy ? Theme.colors.accentPrimary : Theme.colors.textSecondary
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        Rectangle { Layout.fillHeight: true; implicitWidth: 1; color: Theme.colors.glassBorder }

        // 2. Main Content Area
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            // App Detail Page Overlay (Mac App Store style)
            ColumnLayout {
                visible: storeWin.selectedApp !== null
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg

                AetherButton {
                    implicitHeight: 30
                    text: qsTr("‹ Retour")
                    variant: AetherButton.Variant.Ghost
                    onClicked: storeWin.selectedApp = null
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: detailHead.implicitHeight + Theme.spacing.xl * 2
                    elevated: true
                    RowLayout {
                        id: detailHead
                        anchors.fill: parent
                        spacing: Theme.spacing.lg

                        AppBadgeIcon {
                            visible: storeWin.selectedApp !== null
                            iconName: storeWin.selectedApp ? (storeWin.selectedApp.icon || "") : ""
                            appTitle: storeWin.selectedApp ? storeWin.selectedApp.name : ""
                            accentColor: storeWin.selectedApp ? (storeWin.selectedApp.accent || Theme.colors.accentPrimary) : Theme.colors.accentPrimary
                            boxSize: 88
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.xs
                            Text {
                                text: storeWin.selectedApp ? storeWin.selectedApp.name : ""
                                font.family: Theme.typography.familyUi; font.pixelSize: 26; font.weight: Font.Bold
                                color: Theme.colors.textPrimary
                            }
                            Text {
                                text: storeWin.selectedApp ? ((storeWin.selectedApp.category || "Application") + " · " + (storeWin.selectedApp.source || "Flatpak") + " · ★ " + (storeWin.selectedApp.rating || "4.8")) : ""
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.captionSize
                                color: Theme.colors.textSecondary
                            }
                            RowLayout {
                                Layout.topMargin: Theme.spacing.xs
                                spacing: Theme.spacing.sm
                                readonly property bool installed: storeWin.selectedApp
                                    ? storeWin.isAppInstalled(storeWin.selectedApp.id, storeWin.selectedApp.name, storeWin.selectedApp.icon)
                                    : false
                                AetherButton {
                                    text: parent.installed ? qsTr("Ouvrir") : qsTr("OBTENIR")
                                    variant: AetherButton.Variant.Primary
                                    onClicked: {
                                        if (parent.installed) {
                                            AppLauncher.launchDesktopApp(storeWin.selectedApp.id, [storeWin.selectedApp.icon || storeWin.selectedApp.id, storeWin.selectedApp.name.toLowerCase()])
                                        } else {
                                            store.installApp(storeWin.selectedApp.source || "Flatpak", storeWin.selectedApp.id)
                                        }
                                    }
                                }
                                AetherButton {
                                    visible: parent.installed
                                    text: qsTr("Épingler au dock")
                                    variant: AetherButton.Variant.Secondary
                                    onClicked: AetherSettings.pinApp(storeWin.selectedApp.id + ".desktop", storeWin.selectedApp.name, storeWin.selectedApp.icon || storeWin.selectedApp.id, [storeWin.selectedApp.id])
                                }
                                AetherButton {
                                    visible: parent.installed
                                    text: qsTr("Désinstaller")
                                    variant: AetherButton.Variant.Danger
                                    onClicked: store.removeApp(storeWin.selectedApp.source || "Flatpak", storeWin.selectedApp.id)
                                }
                            }
                        }
                    }
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: descCol.implicitHeight + Theme.spacing.lg * 2
                    ColumnLayout {
                        id: descCol
                        anchors.fill: parent
                        spacing: Theme.spacing.sm
                        Text {
                            text: qsTr("Présentation")
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleMediumSize; font.weight: Font.DemiBold
                            color: Theme.colors.textPrimary
                        }
                        Text {
                            Layout.fillWidth: true
                            text: storeWin.selectedApp ? storeWin.selectedApp.desc : ""
                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                            color: Theme.colors.textSecondary
                            wrapMode: Text.WordWrap
                        }
                        Text {
                            text: qsTr("Identifiant : ") + (storeWin.selectedApp ? storeWin.selectedApp.id : "")
                            font.family: Theme.typography.familyMono; font.pixelSize: 11
                            color: Theme.colors.textSecondary
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }

            // Tab 0: Découvrir (Mac App Store Editorial + Search Results)
            Controls.ScrollView {
                visible: storeWin.selectedApp === null && storeWin.currentTab === 0
                anchors.fill: parent
                contentWidth: availableWidth

                ColumnLayout {
                    width: parent.width
                    anchors.margins: Theme.spacing.xl
                    Layout.margins: Theme.spacing.xl
                    spacing: Theme.spacing.lg

                    // Search Results Section (when user searched)
                    ColumnLayout {
                        visible: store.searchResults.length > 0 || storeWin.lastQuery.length > 0
                        Layout.fillWidth: true
                        Layout.margins: Theme.spacing.xl
                        spacing: Theme.spacing.sm

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Résultats pour « %1 » (%2)").arg(storeWin.lastQuery).arg(store.searchResults.length)
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.Bold
                                color: Theme.colors.textPrimary
                            }
                            AetherButton {
                                implicitHeight: 28
                                text: qsTr("Effacer")
                                variant: AetherButton.Variant.Ghost
                                onClicked: { storeWin.lastQuery = ""; searchBox.text = ""; store.searchApps("") }
                            }
                        }

                        Repeater {
                            model: store.searchResults
                            delegate: AetherCard {
                                id: srCard
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 62
                                RowLayout {
                                    anchors.fill: parent
                                    spacing: Theme.spacing.md
                                    AppBadgeIcon {
                                        iconName: srCard.modelData.id
                                        appTitle: srCard.modelData.name
                                        boxSize: 42
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Text {
                                            text: srCard.modelData.name
                                            textFormat: Text.PlainText
                                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                            color: Theme.colors.textPrimary; elide: Text.ElideRight
                                        }
                                        Text {
                                            text: srCard.modelData.description + " · " + srCard.modelData.source
                                            textFormat: Text.PlainText
                                            font.family: Theme.typography.familyUi; font.pixelSize: 11
                                            color: Theme.colors.textSecondary; elide: Text.ElideRight
                                        }
                                    }
                                    AetherButton {
                                        implicitHeight: 28
                                        text: storeWin.isAppInstalled(srCard.modelData.id, srCard.modelData.name, "") ? qsTr("Ouvrir") : qsTr("OBTENIR")
                                        variant: Theme.colors.accentPrimary ? AetherButton.Variant.Primary : AetherButton.Variant.Secondary
                                        onClicked: {
                                            if (storeWin.isAppInstalled(srCard.modelData.id, srCard.modelData.name, "")) {
                                                AppLauncher.launchDesktopApp(srCard.modelData.id, [srCard.modelData.id, srCard.modelData.name.toLowerCase()])
                                            } else {
                                                store.installApp(srCard.modelData.source, srCard.modelData.id)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Mac App Store Editorial Hero Banner
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.leftMargin: Theme.spacing.xl
                        Layout.rightMargin: Theme.spacing.xl
                        Layout.topMargin: Theme.spacing.xl
                        implicitHeight: 190
                        radius: Theme.radius.lg
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0.0; color: Theme.colors.accentHover }
                            GradientStop { position: 0.55; color: Theme.colors.accentPrimary }
                            GradientStop { position: 1.0; color: "#7C3AED" }
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: Theme.spacing.xl
                            spacing: Theme.spacing.lg

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing.xs
                                Text {
                                    text: qsTr("À LA UNE · SÉLECTION AETHER")
                                    font.family: Theme.typography.familyUi; font.pixelSize: 11; font.weight: Font.Bold
                                    color: Qt.rgba(1, 1, 1, 0.78)
                                }
                                Text {
                                    text: qsTr("Zen Browser & Création")
                                    font.family: Theme.typography.familyUi; font.pixelSize: 26; font.weight: Font.Bold
                                    color: Theme.colors.textOnAccent
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Découvrez les applications Flatpak & Fedora optimisées pour votre bureau Wayland.")
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                    color: Qt.rgba(1, 1, 1, 0.88)
                                    wrapMode: Text.WordWrap
                                }
                                RowLayout {
                                    Layout.topMargin: Theme.spacing.xs
                                    spacing: Theme.spacing.sm
                                    AetherButton {
                                        text: storeWin.isAppInstalled("app.zen_browser.zen", "Zen Browser", "app.zen_browser.zen") ? qsTr("Ouvrir Zen Browser") : qsTr("OBTENIR Zen Browser")
                                        variant: AetherButton.Variant.Secondary
                                        onClicked: storeWin.selectedApp = storeWin.catalogApps[14]
                                    }
                                    AetherButton {
                                        text: qsTr("Explorer Blender")
                                        variant: AetherButton.Variant.Ghost
                                        onClicked: storeWin.selectedApp = storeWin.catalogApps[0]
                                    }
                                }
                            }

                            AppBadgeIcon {
                                iconName: "app.zen_browser.zen"
                                appTitle: "Zen"
                                accentColor: Theme.colors.statusWarning
                                boxSize: 96
                            }
                        }
                    }

                    // Indispensables Grid (Mac App Store 2-column app rows)
                    Text {
                        Layout.leftMargin: Theme.spacing.xl
                        text: qsTr("Les indispensables")
                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleLargeSize; font.weight: Font.Bold
                        color: Theme.colors.textPrimary
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: Theme.spacing.xl
                        Layout.rightMargin: Theme.spacing.xl
                        Layout.bottomMargin: Theme.spacing.xl
                        columns: 2
                        columnSpacing: Theme.spacing.md
                        rowSpacing: Theme.spacing.md

                        Repeater {
                            model: storeWin.catalogApps
                            delegate: AetherCard {
                                id: featCard
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 82

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: storeWin.selectedApp = featCard.modelData
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: Theme.spacing.md

                                    AppBadgeIcon {
                                        iconName: featCard.modelData.icon
                                        appTitle: featCard.modelData.name
                                        accentColor: featCard.modelData.accent
                                        boxSize: 52
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        Text {
                                            Layout.fillWidth: true
                                            text: featCard.modelData.name
                                            font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                            color: Theme.colors.textPrimary; elide: Text.ElideRight
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: featCard.modelData.category + " · " + featCard.modelData.desc
                                            font.family: Theme.typography.familyUi; font.pixelSize: 11
                                            color: Theme.colors.textSecondary; elide: Text.ElideRight
                                        }
                                    }

                                    readonly property bool installed: storeWin.isAppInstalled(featCard.modelData.id, featCard.modelData.name, featCard.modelData.icon)
                                    AetherButton {
                                        implicitHeight: 28
                                        text: parent.installed ? qsTr("OUVRIR") : qsTr("OBTENIR")
                                        variant: parent.installed ? AetherButton.Variant.Secondary : AetherButton.Variant.Primary
                                        onClicked: {
                                            if (parent.installed) {
                                                AppLauncher.launchDesktopApp(featCard.modelData.id, [featCard.modelData.icon, featCard.modelData.name.toLowerCase()])
                                            } else {
                                                store.installApp(featCard.modelData.source, featCard.modelData.id)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Tabs 4, 5, 6, 7: Category Pages (Créer, Travailler, Jouer, Internet)
            ColumnLayout {
                visible: storeWin.selectedApp === null && storeWin.currentTab >= 4
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                readonly property string catName: {
                    switch (storeWin.currentTab) {
                    case 4: return "Créer"
                    case 5: return "Travailler"
                    case 6: return "Jouer"
                    default: return "Internet"
                    }
                }

                Text {
                    text: parent.catName
                    font.family: Theme.typography.familyUi; font.pixelSize: 26; font.weight: Font.Bold
                    color: Theme.colors.textPrimary
                }

                GridView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    cellWidth: Math.max(320, Math.floor(width / 2))
                    cellHeight: 96
                    model: storeWin.appsForCategory(parent.catName)

                    delegate: Item {
                        id: catCell
                        required property var modelData
                        width: GridView.view.cellWidth - 8
                        height: GridView.view.cellHeight - 8

                        AetherCard {
                            anchors.fill: parent
                            MouseArea {
                                anchors.fill: parent
                                onClicked: storeWin.selectedApp = catCell.modelData
                            }
                            RowLayout {
                                anchors.fill: parent
                                spacing: Theme.spacing.md
                                AppBadgeIcon {
                                    iconName: catCell.modelData.icon
                                    appTitle: catCell.modelData.name
                                    accentColor: catCell.modelData.accent
                                    boxSize: 54
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        Layout.fillWidth: true
                                        text: catCell.modelData.name
                                        font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                        color: Theme.colors.textPrimary; elide: Text.ElideRight
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: catCell.modelData.desc
                                        font.family: Theme.typography.familyUi; font.pixelSize: 11
                                        color: Theme.colors.textSecondary; elide: Text.ElideRight
                                    }
                                }
                                readonly property bool installed: storeWin.isAppInstalled(catCell.modelData.id, catCell.modelData.name, catCell.modelData.icon)
                                AetherButton {
                                    implicitHeight: 28
                                    text: parent.installed ? qsTr("OUVRIR") : qsTr("OBTENIR")
                                    variant: parent.installed ? AetherButton.Variant.Secondary : AetherButton.Variant.Primary
                                    onClicked: {
                                        if (parent.installed) {
                                            AppLauncher.launchDesktopApp(catCell.modelData.id, [catCell.modelData.icon, catCell.modelData.name.toLowerCase()])
                                        } else {
                                            store.installApp(catCell.modelData.source, catCell.modelData.id)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Tab 1: Applications Installées
            ColumnLayout {
                visible: storeWin.selectedApp === null && storeWin.currentTab === 1
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Applications installées (%1)").arg(store.installedList.length)
                        font.family: Theme.typography.familyUi; font.pixelSize: 24; font.weight: Font.Bold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        text: qsTr("Actualiser")
                        variant: AetherButton.Variant.Secondary
                        onClicked: store.refreshInstalled()
                    }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: store.installedList
                    delegate: AetherCard {
                        id: instCard
                        required property var modelData
                        width: ListView.view.width
                        height: 58
                        RowLayout {
                            anchors.fill: parent
                            spacing: Theme.spacing.md
                            AppBadgeIcon {
                                iconName: instCard.modelData.id
                                appTitle: instCard.modelData.name
                                boxSize: 38
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    text: instCard.modelData.name
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.DemiBold
                                    color: Theme.colors.textPrimary; elide: Text.ElideRight
                                }
                                Text {
                                    text: instCard.modelData.id + " · " + instCard.modelData.source
                                    textFormat: Text.PlainText
                                    font.family: Theme.typography.familyMono; font.pixelSize: 10
                                    color: Theme.colors.textSecondary; elide: Text.ElideRight
                                }
                            }
                            AetherButton {
                                implicitHeight: 28
                                text: qsTr("Ouvrir")
                                variant: AetherButton.Variant.Secondary
                                onClicked: AppLauncher.launchDesktopApp(instCard.modelData.id, [instCard.modelData.id])
                            }
                            AetherButton {
                                implicitHeight: 28
                                text: qsTr("Supprimer")
                                variant: AetherButton.Variant.Danger
                                onClicked: store.removeApp(instCard.modelData.source, instCard.modelData.id)
                            }
                        }
                    }
                }
            }

            // Tab 2: Mises à jour
            ColumnLayout {
                visible: storeWin.selectedApp === null && storeWin.currentTab === 2
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Mises à jour (%1)").arg(store.updatesList.length)
                        font.family: Theme.typography.familyUi; font.pixelSize: 24; font.weight: Font.Bold
                        color: Theme.colors.textPrimary
                    }
                    AetherButton {
                        text: qsTr("Vérifier")
                        variant: AetherButton.Variant.Secondary
                        onClicked: store.refreshUpdates()
                    }
                    AetherButton {
                        visible: store.updatesList.length > 0
                        text: qsTr("Tout mettre à jour")
                        variant: AetherButton.Variant.Primary
                        onClicked: store.updateAll()
                    }
                }

                Text {
                    visible: store.updatesList.length === 0
                    Layout.fillWidth: true
                    Layout.topMargin: Theme.spacing.xl
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Toutes vos applications sont à jour.")
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                    color: Theme.colors.textSecondary
                }

                ListView {
                    visible: store.updatesList.length > 0
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: store.updatesList
                    delegate: AetherCard {
                        id: updCard
                        required property var modelData
                        width: ListView.view.width
                        height: 52
                        RowLayout {
                            anchors.fill: parent
                            Text {
                                Layout.fillWidth: true
                                text: updCard.modelData.name + "  (" + updCard.modelData.source + ")"
                                textFormat: Text.PlainText
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize; font.weight: Font.Medium
                                color: Theme.colors.textPrimary
                            }
                            Text {
                                text: updCard.modelData.version
                                font.family: Theme.typography.familyMono; font.pixelSize: 11
                                color: Theme.colors.statusSuccess
                            }
                        }
                    }
                }
                Item { Layout.fillHeight: true; visible: store.updatesList.length === 0 }
            }

            // Tab 3: Dépôts auxiliaires
            ColumnLayout {
                visible: storeWin.selectedApp === null && storeWin.currentTab === 3
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.md

                Text {
                    text: qsTr("Sources & Dépôts (Flatpak, COPR)")
                    font.family: Theme.typography.familyUi; font.pixelSize: 24; font.weight: Font.Bold
                    color: Theme.colors.textPrimary
                }

                AetherCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: repoAddCol.implicitHeight + Theme.spacing.lg * 2
                    ColumnLayout {
                        id: repoAddCol
                        anchors.fill: parent
                        spacing: Theme.spacing.sm

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.sm
                            AetherTextField { id: flatpakNameField; implicitWidth: 130; placeholderText: qsTr("Nom (ex: flathub)") }
                            AetherTextField { id: flatpakUrlField; Layout.fillWidth: true; placeholderText: qsTr("URL .flatpakrepo") }
                            AetherButton { text: qsTr("Ajouter Flatpak"); variant: AetherButton.Variant.Primary; onClicked: store.addFlatpakRemote(flatpakNameField.text, flatpakUrlField.text) }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing.sm
                            AetherTextField { id: coprField; Layout.fillWidth: true; placeholderText: qsTr("Dépôt DNF Copr (ex: utilisateur/projet)") }
                            AetherButton { text: qsTr("Activer Copr"); onClicked: store.enableCoprRepo(coprField.text) }
                        }
                    }
                }

                Text {
                    text: qsTr("Dépôts actifs (%1)").arg(store.reposList.length)
                    font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.titleMediumSize; font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: Theme.spacing.xs
                    model: store.reposList
                    delegate: AetherCard {
                        id: repoCard
                        required property var modelData
                        width: ListView.view.width
                        height: 46
                        RowLayout {
                            anchors.fill: parent
                            Text {
                                Layout.fillWidth: true
                                text: repoCard.modelData.name
                                textFormat: Text.PlainText
                                font.family: Theme.typography.familyUi; font.pixelSize: Theme.typography.bodySize
                                color: Theme.colors.textPrimary; elide: Text.ElideRight
                            }
                            Text {
                                text: repoCard.modelData.type
                                font.family: Theme.typography.familyMono; font.pixelSize: 11
                                color: Theme.colors.accentPrimary
                            }
                        }
                    }
                }
            }
        }
    }
}
