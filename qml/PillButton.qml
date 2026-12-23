import QtQuick

// A small rounded button with a press squish.
Rectangle {
    id: b
    property string text
    property color tint: Ui.card
    property color textColor: Ui.text
    property bool primary: false
    property bool checked: false
    property bool enabledLook: true
    readonly property bool down: mouse.pressed
    signal clicked()

    // By keyboard and for screen readers.
    activeFocusOnTab: enabledLook
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: if (enabledLook) clicked()
    Keys.onPressed: (e) => { if (e.key === Qt.Key_Space || e.key === Qt.Key_Return || e.key === Qt.Key_Enter) { e.accepted = true; if (enabledLook) clicked() } }

    implicitWidth: label.implicitWidth + 24
    implicitHeight: 28
    radius: height / 2
    color: checked ? Qt.rgba(tint.r, tint.g, tint.b, 0.35)
                   : primary ? tint
                   : mouse.containsMouse ? Ui.line : Ui.cardHover   // seen on a card too
    border.width: activeFocus ? 2 : checked ? 1 : 0
    border.color: activeFocus ? Ui.info : tint
    opacity: enabledLook ? 1 : 0.45
    scale: mouse.pressed ? 0.94 : 1
    Behavior on scale { NumberAnimation { duration: 90; easing.type: Easing.OutQuad } }
    Behavior on color { ColorAnimation { duration: 120 } }

    Text {
        id: label
        anchors.centerIn: parent
        text: b.text
        color: b.primary ? "#0A0A0C" : b.textColor
        font.pixelSize: Ui.body
        font.weight: b.primary ? Font.DemiBold : Font.Medium
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        enabled: b.enabledLook
        onClicked: b.clicked()
    }
}
