import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Start a Claude Code session, or find an old one and pick it up again.
Rectangle {
    id: pane
    property string folder: options.folders.length ? options.folders[0] : ""
    // "new" or "old"
    property string side: "new"
    signal closed()
    signal chatRequested(string title, string text)

    onVisibleChanged: if (visible && side === "old") agentSessions.search("")
    onSideChanged: if (side === "old") agentSessions.search(words.text)

    implicitHeight: col.implicitHeight + 24
    radius: Ui.r(14)
    border.width: Ui.edgeWidth
    border.color: Ui.edge
    color: Ui.card

    FolderDialog {
        id: dialog
        title: qsTr("The project's folder")
        onAccepted: {
            const p = decodeURIComponent(selectedFolder.toString())
            pane.folder = shell.windows ? p.replace(/^file:\/\/\//, "") : p.replace(/^file:\/\//, "")
        }
    }

    ColumnLayout {
        id: col
        x: 12; y: 12
        width: parent.width - 24
        spacing: 10
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            PillButton { text: qsTr("New session"); checked: pane.side === "new"; tint: Ui.accent; onClicked: pane.side = "new" }
            PillButton { text: qsTr("Past sessions"); checked: pane.side === "old"; tint: Ui.accent; onClicked: pane.side = "old" }
            Item { Layout.fillWidth: true }
            IconButton { size: 24; iconSize: 13; filled: false; icon: Ui.icons.close; tip: qsTr("Close"); onClicked: pane.closed() }
        }

        // ---- a new one
        Flow {
            visible: pane.side === "new"
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: options.folders.slice(0, 8)
                PillButton {
                    required property string modelData
                    text: modelData.split(/[\/\\]/).filter(s => s.length).pop() || modelData
                    implicitHeight: 24
                    checked: pane.folder === modelData
                    tint: Ui.accent
                    onClicked: pane.folder = modelData
                }
            }
            PillButton { text: qsTr("Another folder…"); implicitHeight: 24; textColor: Ui.info; onClicked: dialog.open() }
        }
        Text {
            visible: pane.side === "new" && pane.folder.length > 0
            Layout.fillWidth: true
            text: pane.folder
            color: Ui.faint; font.pixelSize: Ui.small; font.family: Ui.mono; elide: Text.ElideMiddle
        }
        Field {
            id: ask
            visible: pane.side === "new"
            Layout.fillWidth: true
            placeholder: qsTr("What should Claude do? (optional)")
            onAccepted: startBtn.clicked()
        }
        PillButton {
            id: startBtn
            visible: pane.side === "new"
            Layout.alignment: Qt.AlignRight
            text: qsTr("Open in a terminal")
            primary: true; tint: Ui.accent
            enabledLook: pane.folder.length > 0
            onClicked: if (pane.folder.length && agentSessions.launch(pane.folder, ask.text)) { ask.text = ""; pane.closed() }
        }

        // ---- old ones
        Field {
            id: words
            visible: pane.side === "old"
            Layout.fillWidth: true
            multiline: false
            placeholder: qsTr("Search everything that was said")
            onInputTextChanged: later.restart()
            onAccepted: agentSessions.search(text)
            Timer { id: later; interval: 350; onTriggered: agentSessions.search(words.text) }
        }
        Text {
            visible: pane.side === "old" && (agentSessions.searching || agentSessions.found.length === 0)
            text: agentSessions.searching ? qsTr("Searching…") : qsTr("Nothing found.")
            color: Ui.faint; font.pixelSize: Ui.small
        }
        Repeater {
            model: pane.side === "old" && pane.visible ? agentSessions.found.slice(0, 20) : []
            Rectangle {
                id: old
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 44
                radius: Ui.r(10)
                color: oldHover.hovered ? Ui.cardHover : "transparent"
                HoverHandler { id: oldHover }
                ColumnLayout {
                    anchors.left: parent.left; anchors.leftMargin: 8
                    anchors.right: actions.left; anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 1
                    Text { Layout.fillWidth: true; text: old.modelData.title || qsTr("Untitled"); color: Ui.text; font.pixelSize: Ui.body; elide: Text.ElideRight; textFormat: Text.PlainText }
                    Text {
                        Layout.fillWidth: true
                        text: old.modelData.project + "  ·  " + new Date(old.modelData.at).toLocaleString(Qt.locale(shell.language === "ar" ? "ar_MA" : (shell.language || Qt.locale().name)), "d MMM HH:mm")
                        color: Ui.faint; font.pixelSize: Ui.px(10); elide: Text.ElideRight
                    }
                }
                Row {
                    id: actions
                    anchors.right: parent.right; anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4
                    IconButton { size: 26; iconSize: 14; filled: false; icon: Ui.icons.chat; tip: qsTr("Ask about it in the chat"); onClicked: pane.chatRequested(old.modelData.title, agentSessions.conversation(old.modelData.file)) }
                    PillButton { text: qsTr("Resume"); implicitHeight: 26; onClicked: if (agentSessions.resume(old.modelData.id, old.modelData.cwd)) pane.closed() }
                }
            }
        }
    }
}
