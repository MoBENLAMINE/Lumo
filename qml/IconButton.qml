import QtQuick
import QtQuick.Window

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

    implicitWidth: size
    implicitHeight: size
    radius: size / 2
    color: hover.hovered ? (filled ? Ui.cardHover : Ui.line) : filled ? Ui.card : "transparent"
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

    // Drawn on the window's top layer, so nothing below the button (the
    // page's tabs) covers it.
    Rectangle {
        id: tipBox
        readonly property bool shown: hover.hovered && b.tip.length > 0
        readonly property point at: shown ? b.mapToItem(parent, b.width / 2, b.height) : Qt.point(0, 0)
        parent: b.Window.window ? b.Window.window.contentItem : b
        visible: shown
        z: 10000
        x: Math.max(4, Math.min(at.x - width / 2, parent.width - width - 4))
        y: at.y + 6
        width: tipText.implicitWidth + 16
        height: tipText.implicitHeight + 10
        radius: 6
        color: Ui.cardHover
        border.color: Ui.line
        Text {
            id: tipText
            anchors.centerIn: parent
            text: b.tip
            color: Ui.text
            font.pixelSize: Ui.small
        }
    }
}
