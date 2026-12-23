import QtQuick
import QtQuick.Layouts

// A titled card of SetRows, for settings pages in files of their own (the same
// look as SettingsWindow's own groups, and found by its search too).
ColumnLayout {
    id: g
    readonly property bool isGroup: true
    property string title
    property string footer
    default property alias rows: body.data
    Layout.fillWidth: true
    spacing: 8
    Text {
        visible: g.title.length > 0
        text: g.title.toUpperCase()
        color: Ui.dim
        font.pixelSize: Ui.px(11); font.weight: Font.DemiBold; font.letterSpacing: 0.9
        Layout.leftMargin: 4
    }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: body.implicitHeight
        radius: Ui.r(12)
        color: Ui.card
        border.width: Math.max(1, Ui.edgeWidth)
        border.color: Ui.line
        ColumnLayout { id: body; width: parent.width; spacing: 0 }
    }
    Text {
        visible: g.footer.length > 0
        text: g.footer
        color: Ui.faint; font.pixelSize: Ui.small; wrapMode: Text.Wrap; lineHeight: 1.15
        Layout.fillWidth: true
        Layout.leftMargin: 4; Layout.rightMargin: 4
    }
}
