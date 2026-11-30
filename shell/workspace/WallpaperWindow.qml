pragma ComponentBehavior: Bound
import QtQuick
import Aether.DesignSystem

Window {
    id: bgWin

    flags: Qt.FramelessWindowHint
    color: "#090D16"

    // Default procedural Aether Aurora wallpaper (GPU-accelerated, instant startup)
    Rectangle {
        anchors.fill: parent
        visible: AetherSettings.wallpaperPath.length === 0

        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.isDark ? "#080C18" : "#DBEAFE" }
            GradientStop { position: 0.45; color: Theme.isDark ? "#0F1B33" : "#BFDBFE" }
            GradientStop { position: 1.0; color: Theme.isDark ? "#131126" : "#E0E7FF" }
        }

        // Top-left cyan/blue nebula glow
        Rectangle {
            width: parent.width * 0.65
            height: width
            x: -width * 0.22
            y: -height * 0.25
            radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0.0; color: Theme.isDark ? Qt.rgba(56 / 255, 189 / 255, 248 / 255, 0.28) : Qt.rgba(59 / 255, 130 / 255, 246 / 255, 0.32) }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        // Bottom-right indigo/violet aurora glow
        Rectangle {
            width: parent.width * 0.72
            height: width
            x: parent.width * 0.42
            y: parent.height * 0.28
            radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0.0; color: Theme.isDark ? Qt.rgba(99 / 255, 102 / 255, 241 / 255, 0.30) : Qt.rgba(139 / 255, 92 / 255, 246 / 255, 0.28) }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        // Center-bottom subtle horizon accent (highlights glass taskbar blur)
        Rectangle {
            width: parent.width * 0.50
            height: parent.height * 0.45
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: -height * 0.35
            radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(59 / 255, 130 / 255, 246 / 255, 0.22) }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }
    }

    // Custom user wallpaper image (when set via AetherSettings.wallpaperPath)
    Image {
        anchors.fill: parent
        visible: AetherSettings.wallpaperPath.length > 0
        source: AetherSettings.wallpaperPath.length > 0
            ? (AetherSettings.wallpaperPath.startsWith("/") ? ("file://" + AetherSettings.wallpaperPath) : AetherSettings.wallpaperPath)
            : ""
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        smooth: true
    }
}
