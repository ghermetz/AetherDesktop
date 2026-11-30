pragma ComponentBehavior: Bound
import QtQuick
import Aether.DesignSystem

/**
 * One of the shell's own glyphs (libraries/components/icons), embedded as a resource and drawn in
 * a single color: the icon set does not depend on the icon theme installed on the machine.
 * Theme icons remain available for applications through plain "image://theme/<name>" sources.
 */
Item {
    id: root

    property string name: ""
    property color color: Theme.colors.textPrimary
    property int size: 20

    implicitWidth: size
    implicitHeight: size

    Image {
        anchors.fill: parent
        // color.toString() is already "#rrggbb": the provider takes "<path>#<color>".
        source: root.name.length > 0 ? "image://theme/qrc:/aether/icons/" + root.name + ".svg" + root.color.toString() : ""
        sourceSize: Qt.size(root.size * 2, root.size * 2)
        fillMode: Image.PreserveAspectFit
        smooth: true
    }
}
