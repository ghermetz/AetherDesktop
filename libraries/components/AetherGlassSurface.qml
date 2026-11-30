import QtQuick
import Aether.DesignSystem

Item {
    id: root

    property int cornerRadius: Theme.radius.lg
    property bool showHighlight: true
    property alias glassContent: contentItem.data

    implicitWidth: 200
    implicitHeight: 56

    // Liquid Glass tint base
    Rectangle {
        id: baseRect
        anchors.fill: parent
        radius: root.cornerRadius
        color: Theme.colors.glassTint
        border.width: 1
        border.color: Theme.colors.glassBorder

        Behavior on color {
            ColorAnimation { duration: Theme.motion.normal; easing.type: Easing.OutCubic }
        }
        Behavior on border.color {
            ColorAnimation { duration: Theme.motion.normal; easing.type: Easing.OutCubic }
        }
    }

    // Diagonal Liquid Glass specular sheen (like Apple/Deepin glass)
    Rectangle {
        visible: root.showHighlight && !Theme.isHighContrast
        anchors.fill: parent
        anchors.margins: 1
        radius: Math.max(0, root.cornerRadius - 1)
        border.width: 1
        border.color: Theme.colors.glassHighlight
        gradient: Gradient {
            orientation: Gradient.Vertical
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.12) }
            GradientStop { position: 0.35; color: Qt.rgba(1, 1, 1, 0.03) }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.06) }
        }
    }

    Item {
        id: contentItem
        anchors.fill: parent
    }
}
