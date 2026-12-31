import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window

// Every change of a project since its last commit, file by file. Click a line
// to say something about it; your notes go to the session as one message.
Window {
    id: win
    contentItem.LayoutMirroring.enabled: Ui.rtl
    contentItem.LayoutMirroring.childrenInherit: true
    title: qsTr("Review the changes")
    transientParent: null
    width: 980; height: 720
    minimumWidth: 640; minimumHeight: 400
    color: Ui.islandLow

    property string folder
    property string sessionId
    property var files: []
    property string error
    property bool loading: false
    property int current: 0
    readonly property var file: files[current] || null
    // [{ path, n, line, text }]
    property var notes: []
    property int writingAt: -1

    function open(path, session) {
        if (path !== folder || session !== sessionId) notes = []
        folder = path; sessionId = session
        reload()
        show(); raise(); requestActivate()
    }
    function reload() { loading = true; error = ""; writingAt = -1; git.review(folder) }
    function send() {
        const text = qsTr("My review of your changes:") + "\n\n"
                   + notes.map(n => "- `" + n.path + "`" + (n.n > 0 ? ":" + n.n : "") + " (`" + n.line.trim().slice(0, 120) + "`): " + n.text).join("\n")
        const how = hub.tell(sessionId, text)
        if (how === "" || (how === "other" && agentSessions.way(sessionId) === "")) { error = qsTr("This session can't be reached any more."); return }
        notes = []
        close()
    }

    TitleBar {}
    Connections {
        target: git
        function onChanges(folder, files, error) {
            if (folder !== win.folder) return
            win.loading = false
            win.files = files
            win.error = error
            win.current = Math.max(0, Math.min(win.current, files.length - 1))
        }
    }
    Shortcut { sequences: ["Escape"]; onActivated: win.writingAt >= 0 ? win.writingAt = -1 : win.close() }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ---- files
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 270
            color: Ui.island
            ListView {
                anchors.fill: parent
                anchors.margins: 10
                clip: true
                spacing: 2
                model: win.files
                ScrollBar.vertical: ScrollBar {}
                delegate: Rectangle {
                    id: row
                    required property var modelData
                    required property int index
                    width: ListView.view.width
                    height: 44
                    radius: Ui.r(8)
                    color: win.current === index ? Ui.cardHover : rowHover.hovered ? Ui.card : "transparent"
                    HoverHandler { id: rowHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: { win.current = row.index; win.writingAt = -1 } }
                    Column {
                        x: 10; anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 20
                        Text { width: parent.width; text: row.modelData.path.split("/").pop(); color: Ui.text; font.pixelSize: Ui.body; elide: Text.ElideMiddle }
                        Text {
                            width: parent.width; elide: Text.ElideMiddle
                            textFormat: Text.PlainText
                            text: "+" + row.modelData.added + " −" + row.modelData.removed + "   " + row.modelData.path.split("/").slice(0, -1).join("/")
                            color: Ui.faint; font.pixelSize: Ui.px(10)
                        }
                    }
                }
            }
        }

        // ---- the file
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 14
            spacing: 10
            RowLayout {
                Layout.fillWidth: true
                Text { Layout.fillWidth: true; text: win.file ? win.file.path : ""; color: Ui.text; font.pixelSize: Ui.title; font.family: Ui.headFont; font.weight: Font.DemiBold; elide: Text.ElideMiddle }
                PillButton { text: qsTr("Refresh"); onClicked: win.reload() }
            }
            Text {
                visible: win.loading || win.error.length > 0 || win.files.length === 0
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: win.loading ? qsTr("Reading the changes…") : win.error || qsTr("No change since the last commit.")
                color: win.error ? Ui.bad : Ui.dim; font.pixelSize: Ui.body
            }
            ListView {
                id: linesView
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: win.file ? win.file.lines : []
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                delegate: Column {
                    id: line
                    required property var modelData
                    required property int index
                    readonly property var note: win.file ? win.notes.find(n => n.path === win.file.path && n.at === index) : undefined
                    width: ListView.view.width
                    Rectangle {
                        width: parent.width
                        height: code.implicitHeight + 3
                        readonly property color mark: line.modelData.t === "+" ? Ui.good : line.modelData.t === "-" ? Ui.bad : "transparent"
                        color: line.modelData.t === " " || line.modelData.t === "…" ? (lineHover.hovered ? Ui.card : "transparent") : Qt.rgba(mark.r, mark.g, mark.b, lineHover.hovered ? 0.24 : 0.14)
                        HoverHandler { id: lineHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: if (line.modelData.t !== "…" && win.sessionId.length) win.writingAt = win.writingAt === line.index ? -1 : line.index }
                        Text { width: 44; horizontalAlignment: Text.AlignRight; text: line.modelData.n > 0 ? line.modelData.n : ""; color: Ui.faint; font.pixelSize: Ui.px(11); font.family: Ui.mono }
                        Text {
                            id: code
                            x: 54; width: parent.width - 60
                            text: line.modelData.t === "…" ? "⋯" : line.modelData.t + " " + line.modelData.s
                            color: line.modelData.t === "…" ? Ui.faint : Ui.text
                            font.pixelSize: Ui.px(12); font.family: Ui.mono
                            wrapMode: Text.WrapAnywhere
                            textFormat: Text.PlainText
                        }
                    }
                    Text {
                        visible: line.note !== undefined && win.writingAt !== line.index
                        x: 54; width: parent.width - 60
                        topPadding: 4; bottomPadding: 6
                        text: line.note ? line.note.text : ""
                        color: Ui.info; font.pixelSize: Ui.body; wrapMode: Text.Wrap; textFormat: Text.PlainText
                    }
                    Loader {
                        active: win.writingAt === line.index
                        x: 54; width: parent.width - 60
                        sourceComponent: Field {
                            placeholder: qsTr("What should change here? Enter to keep the note")
                            Component.onCompleted: { text = line.note ? line.note.text : ""; edit() }
                            onAccepted: {
                                const path = win.file.path
                                const rest = win.notes.filter(n => !(n.path === path && n.at === line.index))
                                if (text.trim().length) rest.push({ path: path, at: line.index, n: line.modelData.n, line: line.modelData.s, text: text.trim() })
                                win.notes = rest
                                win.writingAt = -1
                            }
                        }
                    }
                }
            }
            RowLayout {
                visible: win.sessionId.length > 0
                Layout.fillWidth: true
                Text {
                    Layout.fillWidth: true
                    text: win.notes.length === 0 ? qsTr("Click a line to leave a note for Claude.")
                        : win.notes.length === 1 ? qsTr("1 note") : win.notes.length === 2 ? qsTr("2 notes") : qsTr("%n notes", "", win.notes.length)
                    color: Ui.dim; font.pixelSize: Ui.body
                }
                PillButton { visible: win.notes.length > 0; text: qsTr("Send to the session"); primary: true; tint: Ui.accent; onClicked: win.send() }
            }
        }
    }
}
