import QtQuick
import QtQuick.Layouts

// One setting of a SetGroup: what it is on the left, its control on the right.
// With `wide`, the control goes under the text, as wide as the card.
Item {
    id: row
    readonly property bool isSettingRow: true
    property string title
    property string description
    property bool wide: false
    default property alias controls: box.data
    function flash() { glow.restart() }

    Layout.fillWidth: true
    implicitHeight: wide ? words.implicitHeight + box.implicitHeight + (words.visible ? 38 : 28) : Math.max(words.implicitHeight, box.implicitHeight) + 26
    Rectangle { id: light; anchors.fill: parent; anchors.margins: 3; radius: Ui.r(10); color: Ui.accent; opacity: 0 }
    SequentialAnimation {
        id: glow
        NumberAnimation { target: light; property: "opacity"; to: 0.22; duration: 180 }
        PauseAnimation { duration: 700 }
        NumberAnimation { target: light; property: "opacity"; to: 0; duration: 700 }
    }
    Rectangle { visible: row.y > 0; x: 16; width: parent.width - 32; height: 1; color: Ui.line }
    ColumnLayout {
        id: words
        visible: row.title.length > 0
        x: 16
        y: row.wide ? 13 : (row.height - implicitHeight) / 2
        width: row.wide ? row.width - 32 : row.width - 52 - box.width
        spacing: 3
        Text { Layout.fillWidth: true; text: row.title; color: Ui.text; font.pixelSize: Ui.body + 1; font.weight: Font.Medium; wrapMode: Text.Wrap }
        Text { Layout.fillWidth: true; visible: text.length > 0; text: row.description; color: Ui.dim; font.pixelSize: Ui.small + 1; wrapMode: Text.Wrap; lineHeight: 1.15 }
    }
    GridLayout {
        id: box
        x: row.wide ? 16 : row.width - width - 16
        y: row.wide ? (words.visible ? words.y + words.implicitHeight + 10 : 14) : (row.height - height) / 2
        width: row.wide ? row.width - 32 : implicitWidth
        flow: row.wide ? GridLayout.TopToBottom : GridLayout.LeftToRight
        rows: row.wide ? -1 : 1
        columns: row.wide ? 1 : -1
        columnSpacing: 8; rowSpacing: 8
    }
}
