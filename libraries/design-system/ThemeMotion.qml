import QtQuick

QtObject {
    required property bool reducedMotion

    readonly property int fast: reducedMotion ? 0 : 120
    readonly property int normal: reducedMotion ? 0 : 220
    readonly property int slow: reducedMotion ? 0 : 340
}
