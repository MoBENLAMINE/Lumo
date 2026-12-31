import QtQuick
import QtQuick.Layouts

// The top of a page of Settings: its name and what it holds. The expense
// tracker's theme sets it on a deep green card, as on the phone.
Item {
    id: head
    property string title
    property string subtitle
    readonly property bool deep: Ui.look.nav === "dock"
    // the theme's green, down to where white reads on it
    readonly property color green: { let c = Ui.good; for (let i = 0; i < 20 && 0.2126 * c.r * c.r + 0.7152 * c.g * c.g + 0.0722 * c.b * c.b > 0.09; i++) c = Ui.mix(c, "#000000", 0.1); return c }

    Layout.fillWidth: true
    implicitHeight: words.implicitHeight + (deep ? 44 : 0)
    Rectangle {
        anchors.fill: parent
        visible: head.deep
        radius: Ui.r(16)
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: head.green }
            GradientStop { position: 1; color: Ui.mix(head.green, "#000000", 0.45) }
        }
    }
    ColumnLayout {
        id: words
        x: head.deep ? 24 : 0
        y: head.deep ? 22 : 0
        width: parent.width - 2 * x
        spacing: 4
        Text {
            Layout.fillWidth: true
            text: head.title
            color: head.deep ? "white" : Ui.text
            font.pixelSize: Ui.px(Ui.look.nav === "tabs" ? 36 : 26); font.weight: Ui.look.nav === "tabs" ? Font.Normal : Font.Bold; font.family: Ui.headFont
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            text: head.subtitle
            color: head.deep ? Ui.mix(head.green, "#FFFFFF", 0.85) : Ui.dim
            font.pixelSize: Ui.body; wrapMode: Text.Wrap
        }
    }
}
