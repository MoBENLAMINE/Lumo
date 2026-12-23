import QtQuick
import QtQuick.Controls.Basic

// A drop-down list. `choices`: [{ id, label }]; `value` is the id picked.
ComboBox {
    id: c
    property var choices: []
    property var value
    signal chosen(var id)

    model: choices.map(x => x.label)
    currentIndex: choices.findIndex(x => x.id === value)
    onActivated: (i) => chosen(choices[i].id)
    implicitWidth: 200
    implicitHeight: 32
    background: Rectangle {
        radius: Ui.r(8)
        color: c.hovered ? Ui.cardHover : Ui.card
        border.width: 1
        border.color: c.activeFocus || c.popup.visible ? Ui.accent : Ui.line
    }
    contentItem: Text {
        leftPadding: 12
        rightPadding: 30
        text: c.displayText
        color: Ui.text
        font.pixelSize: Ui.body
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: Icon { x: c.width - width - 10; y: (c.height - height) / 2; size: 14; path: Ui.icons.chevronDown }
    delegate: Component {
        ItemDelegate {
            id: d
            required property int index
            required property var modelData
            width: c.width - 8
            height: 30
            contentItem: Text { text: d.modelData; color: Ui.text; font.pixelSize: Ui.body; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
            background: Rectangle { radius: Ui.r(6); color: c.currentIndex === d.index ? Qt.rgba(Ui.accent.r, Ui.accent.g, Ui.accent.b, 0.14) : d.hovered ? Ui.cardHover : "transparent" }
        }
    }
    popup: Popup {
        y: c.height + 4
        width: c.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 260)
        padding: 4
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: c.popup.visible ? c.delegateModel : null
            currentIndex: c.highlightedIndex
        }
        background: Rectangle { radius: Ui.r(10); color: Ui.light ? Ui.card : Ui.panel; border.color: Ui.line }
    }
}
