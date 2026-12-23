import QtQuick
import QtQuick.Controls.Basic

// A text field for the island and Settings. Enter sends (Shift+Enter: a new
// line); it grows with what you write, up to `maxHeight`.
Rectangle {
    id: f
    property alias text: input.text
    property alias input: input
    property string placeholder
    property bool mono: false
    property bool multiline: true
    property real maxHeight: 110
    // Escape was pressed; the island closes itself then, a dialog may not.
    signal inputTextChanged()
    signal accepted()
    signal escaped()

    function edit() {
        // The island only takes the keyboard when you write in it.
        if (Window.window && Window.window.title === "Lumo") shell.setKeyboard(true)
        input.forceActiveFocus()
    }

    implicitWidth: 220
    implicitHeight: Math.max(32, Math.min(maxHeight, input.implicitHeight + 4))
    radius: 10
    color: Ui.cardHover
    border.width: 1
    border.color: input.activeFocus ? Ui.accent : Ui.line

    ScrollView {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: 2
        anchors.bottomMargin: 2
        TextArea {
            id: input
            // The island stays open while something is written here.
            readonly property bool keepsOpen: true
            placeholderText: f.placeholder
            placeholderTextColor: Ui.faint
            color: Ui.text
            selectionColor: Ui.info
            font.pixelSize: Ui.body
            font.family: f.mono ? Ui.mono : Qt.application.font.family
            wrapMode: f.mono ? TextEdit.WrapAnywhere : TextEdit.Wrap
            verticalAlignment: TextEdit.AlignVCenter
            textFormat: TextEdit.PlainText
            selectByMouse: true
            background: null
            Accessible.name: f.placeholder
            onTextChanged: f.inputTextChanged()
            onActiveFocusChanged: if (activeFocus) f.edit()
            Keys.onPressed: (e) => {
                if (e.key === Qt.Key_Escape) { f.escaped(); return }
                if (e.key !== Qt.Key_Return && e.key !== Qt.Key_Enter) return
                if (f.multiline && (e.modifiers & Qt.ShiftModifier)) return
                e.accepted = true
                f.accepted()
            }
        }
    }
    TapHandler { onTapped: f.edit() }
}
