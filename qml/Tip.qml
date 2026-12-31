import QtQuick
import QtQuick.Window

// A small label for a hovered control. It is drawn on the window's top layer,
// so nothing that comes later in the page (the tabs below, a card) covers it.
Rectangle {
    id: t
    required property Item target
    property alias text: label.text
    property bool shown: false
    property bool above: false        // above the target instead of below
    property bool alignRight: false   // flush with its right edge instead of centred
    property real gap: 6
    property color fill: Ui.panel
    property real fontSize: Ui.small

    readonly property point at: shown && target && parent
        ? target.mapToItem(parent, alignRight ? target.width : target.width / 2, above ? 0 : target.height) : Qt.point(0, 0)
    parent: target && target.Window.window ? target.Window.window.contentItem : null
    visible: shown && parent !== null && text.length > 0
    z: 10000
    x: parent ? Math.max(4, Math.min((alignRight ? at.x - width : at.x - width / 2), parent.width - width - 4)) : 0
    y: above ? at.y - height - gap : at.y + gap
    width: label.implicitWidth + 16
    height: label.implicitHeight + 10
    radius: Ui.r(6)
    color: fill
    border.color: Ui.line
    Text {
        id: label
        anchors.centerIn: parent
        color: Ui.text
        font.pixelSize: t.fontSize
    }
}
