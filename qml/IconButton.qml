import QtQuick

// A round button with an Icon, and a tooltip below it while hovered.
Rectangle {
    id: b
    property string icon
    property string tip
    property bool active: false
    property bool filled: true
    property color tint: Ui.dim
    property color activeTint: Ui.accent
    property real size: 30
    property real iconSize: 16
    signal clicked()

    // By keyboard and for screen readers.
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: tip
    Accessible.onPressAction: clicked()
    Keys.onPressed: (e) => { if (e.key === Qt.Key_Space || e.key === Qt.Key_Return || e.key === Qt.Key_Enter) { e.accepted = true; clicked() } }
    border.width: activeFocus ? 2 : filled ? Ui.edgeWidth : 0
    border.color: activeFocus ? Ui.info : Ui.edge

    implicitWidth: size
    implicitHeight: size
    radius: Ui.rc(size)
    color: hover.hovered ? (filled ? Ui.controlHover : Ui.control) : filled ? Ui.card : "transparent"
    scale: tap.pressed ? 0.9 : 1
    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on scale { NumberAnimation { duration: 80 } }

    Icon {
        anchors.centerIn: parent
        size: b.iconSize
        path: b.icon
        tint: b.active ? b.activeTint : hover.hovered ? Ui.text : b.tint
    }
    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { id: tap; onTapped: b.clicked() }

    Tip { target: b; shown: hover.hovered && b.tip.length > 0; text: b.tip }
}
