import QtQuick
import Aether.DesignSystem

Rectangle {
    id: root

    property bool elevated: false
    property int contentPadding: Theme.spacing.lg

    default property alias content: contentContainer.data

    implicitWidth: contentContainer.childrenRect.width + contentPadding * 2
    implicitHeight: contentContainer.childrenRect.height + contentPadding * 2

    color: elevated ? Theme.colors.bgElevated : Theme.colors.bgSurface
    radius: Theme.radius.md
    border.width: 1
    border.color: Theme.colors.borderSubtle

    Behavior on color {
        ColorAnimation { duration: Theme.motion.normal; easing.type: Easing.OutCubic }
    }

    Item {
        id: contentContainer
        anchors.fill: parent
        anchors.margins: root.contentPadding
    }
}
