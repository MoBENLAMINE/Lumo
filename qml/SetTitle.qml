import QtQuick

// The name above a card of settings, signed by the theme: a station, a star, a
// block, a planet or a lamp's line.
Row {
    id: t
    property string text
    readonly property string kind: Ui.look.nav
    readonly property bool plain: ["words", "stars", "tabs", "line", "orbit"].indexOf(kind) >= 0
    readonly property color mark: Ui.readableOn(Ui.accent, Ui.ground)
    spacing: 8
    Item {
        visible: ["stars", "tabs", "line", "orbit"].indexOf(t.kind) >= 0
        width: 14; height: 14
        anchors.verticalCenter: parent.verticalCenter
        Repeater {
            model: t.kind === "stars" ? 2 : 0
            Rectangle { required property int index; anchors.centerIn: parent; width: 9; height: 9; rotation: index * 45; antialiasing: true; color: t.mark }
        }
        Rectangle { visible: t.kind === "tabs"; anchors.centerIn: parent; width: 9; height: 9; color: t.mark }
        Rectangle { visible: t.kind === "line"; anchors.centerIn: parent; width: 13; height: 13; radius: 6.5; color: Ui.ground; border.width: 3; border.color: t.mark }
        Rectangle { visible: t.kind === "orbit"; anchors.centerIn: parent; width: 14; height: 14; radius: 7; color: "transparent"; border.width: 1; border.color: Ui.faint }
        Rectangle { visible: t.kind === "orbit"; x: 8; y: 0; width: 6; height: 6; radius: 3; color: t.mark }
    }
    Text {
        anchors.verticalCenter: parent.verticalCenter
        text: t.plain ? t.text : t.text.toUpperCase()
        color: t.plain ? Ui.text : Ui.dim
        font.pixelSize: t.kind === "tabs" ? Ui.px(20) : t.plain ? Ui.title : Ui.px(11)
        font.weight: t.kind === "tabs" ? Font.Normal : Font.DemiBold
        font.letterSpacing: t.plain ? 0 : 0.9
        font.family: t.plain ? Ui.headFont : Ui.font
    }
}
