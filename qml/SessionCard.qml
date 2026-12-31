import QtQuick
import QtQuick.Layouts

// One agent session. Folded: what it's doing now and a one-line summary.
// Unfolded: what you asked, Claude's answer, the files it changed (click for
// the diff) and a timeline of its steps.
Rectangle {
    id: card
    required property string sessionId
    required property string agentName
    required property string agentColor
    required property string project
    required property string status
    required property string activity
    required property string prompt
    required property int added
    required property int removed
    required property int tools
    required property var startedAt
    required property var updatedAt
    required property string lastMessage
    required property var steps
    required property var diffs
    required property string url
    required property string deepLink
    required property string cwd
    required property string model
    required property string name
    required property string host
    required property string worktree
    required property var tasks
    required property var subagents
    required property var queued
    required property bool listening
    required property real context
    required property real cost

    property bool open: false
    // Set by the island: false while the panel is hidden, so nothing ticks.
    property bool live: true
    property string openFile: ""
    property bool allSteps: false
    property bool wholeAnswer: false
    property string told: ""
    // look at every change of the folder; put the session in the chat
    signal reviewRequested(string folder, string sessionId)
    signal chatRequested(string sessionId)

    // How you dressed this project (Settings → Agents).
    readonly property var look: options.projectLooks[cwd] || ({})
    readonly property color tint: look.color ? look.color : agentColor
    readonly property var pr: host.length ? null : (git.pullRequests[cwd] || null)
    readonly property int tasksDone: tasks.filter(t => t.status === "completed").length
    readonly property int helpers: subagents.filter(a => a.running).length

    function tell(text) {
        if (!text.trim().length) return false
        const how = hub.tell(sessionId, text)
        told = how === "sent" ? qsTr("Sent") : how === "queued" ? qsTr("Claude reads it at the end of this turn")
             : how === "other" ? (agentSessions.way(sessionId) === "tab" ? qsTr("Typed in its terminal")
                                : agentSessions.way(sessionId) === "background" ? qsTr("Claude carries on in the background") : qsTr("This session can't be reached from here")) : ""
        toldTimer.restart()
        return how.length > 0 && !(how === "other" && agentSessions.way(sessionId) === "")
    }
    Timer { id: toldTimer; interval: 5000; onTriggered: card.told = "" }

    readonly property bool busy: status === "working" || status === "waiting"

    // One row per file: edits to the same file add up; the newest diff is kept.
    readonly property var files: {
        const byPath = {}, order = []
        for (const d of diffs) {
            const key = d.path || d.file
            if (!byPath[key]) { byPath[key] = { file: d.file, path: key, added: 0, removed: 0, lines: d.lines, edits: 0 }; order.push(key) }
            byPath[key].added += d.added
            byPath[key].removed += d.removed
            byPath[key].edits += 1
        }
        return order.map(k => byPath[k])
    }
    readonly property var shownSteps: allSteps ? steps : steps.slice(0, 6)

    function duration() {
        const s = Math.max(0, Math.round(((busy ? Date.now() : updatedAt) - startedAt) / 1000))
        return s < 60 ? qsTr("%1 s").arg(s) : s < 3600 ? qsTr("%1 min").arg(Math.round(s / 60)) : qsTr("%1 h %2").arg(Math.floor(s / 3600)).arg(Math.round(s % 3600 / 60))
    }
    function tag(icon, kind) {
        if (kind === "prompt") return { t: qsTr("You"), c: Ui.accent }
        if (kind === "done") return { t: qsTr("Done"), c: Ui.good }
        const m = {
            Read: [qsTr("Read"), "#7AA2F7"], Edit: [qsTr("Edit"), "#F5A65B"], MultiEdit: [qsTr("Edit"), "#F5A65B"],
            Write: [qsTr("Write"), "#F5A65B"], NotebookEdit: [qsTr("Edit"), "#F5A65B"], Bash: [qsTr("Run"), "#B48CFF"],
            Grep: [qsTr("Search"), "#4FD1C5"], Glob: [qsTr("Search"), "#4FD1C5"], WebFetch: [qsTr("Web"), "#7DD3FC"],
            WebSearch: [qsTr("Web"), "#7DD3FC"], Task: [qsTr("Agent"), "#FF8FB1"], Agent: [qsTr("Agent"), "#FF8FB1"],
            TodoWrite: [qsTr("Plan"), "#C9CDD4"]
        }[icon] || [icon && icon.startsWith("mcp__") ? qsTr("Tool") : (icon || qsTr("Step")), "#9A9AA5"]
        return { t: m[0], c: kind === "fail" ? Ui.bad : Ui.readable(m[1]) }
    }

    width: ListView.view ? ListView.view.width : 400
    implicitHeight: col.implicitHeight + 24
    radius: Ui.r(14)
    readonly property color own: Ui.tone(status)
    color: hover.hovered && !open ? (Ui.look.toned ? Ui.mix(own, Ui.text, 0.07) : Ui.cardHover) : own
    border.width: Math.max(1, Ui.edgeWidth)
    border.color: status === "waiting" ? Ui.soft(Ui.warn, 0.5) : open ? Ui.line : Ui.edge
    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on implicitHeight { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
    clip: true

    HoverHandler { id: hover }

    // Re-read the clock now and then while it runs, for the duration.
    property int tick: 0
    Timer { running: card.live && card.busy; interval: 10000; repeat: true; onTriggered: card.tick++ }

    ColumnLayout {
        id: col
        x: 14; y: 12
        width: parent.width - 28
        spacing: 10

        // ------------------------------------------------ header (click to fold)
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6
            TapHandler { onTapped: card.open = !card.open }

            RowLayout {
                spacing: 8
                Layout.fillWidth: true

                Mascot {
                    size: 24
                    color: card.tint
                    // a look from before the wardrobe had two halves has only `outfit`
                    head: Ui.projectHead(card.look)
                    outfit: Ui.outfitChoice(card.look.outfit || "")
                    mood: card.status === "working" ? "working" : card.status === "error" ? "sad" : card.status === "waiting" ? "alert" : "idle"
                    alive: card.live && card.busy
                    badge: card.status === "waiting"
                }
                ColumnLayout {
                    spacing: 0
                    Layout.fillWidth: true
                    Text {
                        text: card.project || card.agentName
                        horizontalAlignment: Text.AlignLeft
                        color: Ui.text
                        font.pixelSize: Ui.body
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: [card.name && card.name !== card.project ? card.name : card.agentName, card.host].filter(s => s.length > 0).join("  ·  ")
                        horizontalAlignment: Text.AlignLeft
                        color: Ui.faint
                        font.pixelSize: Ui.px(10)
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
                Rectangle {
                    implicitWidth: statusText.implicitWidth + 16
                    implicitHeight: 20
                    radius: Ui.r(10)
                    color: Qt.rgba(Ui.statusColor(card.status).r, Ui.statusColor(card.status).g, Ui.statusColor(card.status).b, 0.16)
                    Text {
                        id: statusText
                        anchors.centerIn: parent
                        color: Ui.statusColor(card.status)
                        font.pixelSize: Ui.px(10)
                        font.weight: Font.DemiBold
                        text: ({ working: qsTr("Working"), waiting: qsTr("Needs you"), done: qsTr("Done"), error: qsTr("Error"), idle: qsTr("Waiting for you") })[card.status] || card.status
                    }
                }
                IconButton { // bring the session's terminal or editor forward
                    size: 26; iconSize: 14; filled: false
                    icon: Ui.icons.jump
                    tip: qsTr("Bring its window forward")
                    onClicked: {
                        // A cloud session opens its own page on claude.ai. Claude Desktop's link opens the
                        // app without going to the session, so it is not used here; a local one comes forward.
                        if (card.url.length) Qt.openUrlExternally(card.url)
                        else if (!card.deepLink.length) agentSessions.focus(card.sessionId)
                    }
                }
                IconButton {
                    size: 26; iconSize: 13; filled: false
                    icon: Ui.icons.close
                    tint: Ui.faint
                    tip: qsTr("Dismiss")
                    onClicked: hub.dismissSession(card.sessionId)
                }
            }

            // now
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Rectangle {
                    width: 7; height: 7; radius: 3.5
                    color: Ui.statusColor(card.status)
                    opacity: 1 - 0.75 * beating.value
                    Pulse { id: beating; running: card.live && card.status === "working"; period: 1400 }
                }
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignLeft
                    text: card.status === "done" ? qsTr("Finished") : card.status === "idle" ? qsTr("Waiting for your next message") : card.activity
                    color: card.busy ? Ui.text : Ui.dim
                    font.pixelSize: Ui.body
                    elide: Text.ElideRight
                }
                Icon {
                    path: card.open ? Ui.icons.chevronUp : Ui.icons.chevronDown
                    tint: Ui.faint
                    size: 14
                }
            }

            // summary
            Text {
                Layout.fillWidth: true
                textFormat: Text.StyledText
                color: Ui.faint
                font.pixelSize: Ui.small
                elide: Text.ElideRight
                text: {
                    card.tick
                    const parts = [card.tools === 1 ? qsTr("1 step") : card.tools === 2 ? qsTr("2 steps") : qsTr("%n steps", "", card.tools)]
                    if (card.files.length) parts.push(card.files.length === 1 ? qsTr("1 file") : card.files.length === 2 ? qsTr("2 files") : qsTr("%n files", "", card.files.length))
                    if (card.added + card.removed) parts.push("<font color='" + Ui.hex(Ui.good) + "'>+" + card.added + "</font> <font color='" + Ui.hex(Ui.bad) + "'>−" + card.removed + "</font>")
                    if (card.helpers) parts.push(card.helpers === 1 ? qsTr("1 sub-agent") : card.helpers === 2 ? qsTr("2 sub-agents") : qsTr("%n sub-agents", "", card.helpers))
                    parts.push(card.duration())
                    return parts.join("  ·  ")
                }
            }

            // how far its list of tasks is
            RowLayout {
                visible: card.tasks.length > 0
                Layout.fillWidth: true
                spacing: 8
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 4; radius: 2
                    color: Ui.line
                    Rectangle {
                        width: parent.width * card.tasksDone / Math.max(1, card.tasks.length); height: 4; radius: 2
                        x: Ui.rtl ? parent.width - width : 0
                        color: Ui.good
                        Behavior on width { enabled: !Ui.reduceMotion; NumberAnimation { duration: 260 } }
                    }
                }
                Text { text: qsTr("%1 of %2").arg(card.tasksDone).arg(card.tasks.length); color: Ui.dim; font.pixelSize: Ui.px(10) }
            }
        }

        // ------------------------------------------------ the session itself
        // its pull request, worktree, model, context and cost
        Flow {
            visible: (card.open && (card.model.length > 0 || card.context >= 0 || card.cost > 0 || card.worktree.length > 0)) || card.pr !== null
            Layout.fillWidth: true
            spacing: 6
            component Chip: Rectangle {
                id: chip
                property string icon
                property string text
                property color tint: Ui.dim
                property bool link: false
                signal clicked()
                visible: text.length > 0
                width: chipRow.implicitWidth + 16; height: 22; radius: Ui.rc(22)
                color: chipHover.hovered && link ? Ui.cardHover : Qt.rgba(tint.r, tint.g, tint.b, 0.12)
                Row {
                    id: chipRow
                    anchors.centerIn: parent
                    spacing: 5
                    Icon { visible: chip.icon.length > 0; anchors.verticalCenter: parent.verticalCenter; path: chip.icon; size: 12; tint: chip.tint }
                    Text { anchors.verticalCenter: parent.verticalCenter; text: chip.text; color: chip.tint; font.pixelSize: Ui.px(10); font.weight: Font.Medium }
                }
                HoverHandler { id: chipHover; cursorShape: chip.link ? Qt.PointingHandCursor : Qt.ArrowCursor }
                TapHandler { enabled: chip.link; onTapped: chip.clicked() }
            }
            Chip {
                link: true
                icon: Ui.icons.branch
                text: !card.pr ? "" : qsTr("PR %1").arg(card.pr.number) + (card.pr.state === "MERGED" ? "  " + qsTr("merged") : card.pr.state === "CLOSED" ? "  " + qsTr("closed")
                    : card.pr.checks === "fail" ? "  " + qsTr("checks failed") : card.pr.checks === "pass" ? "  " + qsTr("checks passed")
                    : card.pr.checks === "pending" ? "  " + qsTr("checks %1/%2").arg(card.pr.passed).arg(card.pr.total) : "")
                tint: !card.pr ? Ui.dim : card.pr.checks === "fail" ? Ui.bad : card.pr.checks === "pass" ? Ui.good : Ui.info
                onClicked: Qt.openUrlExternally(card.pr.url)
            }
            Chip { visible: card.open && text.length > 0; icon: Ui.icons.folder; text: card.worktree }
            Chip { visible: card.open && text.length > 0; text: card.model }
            Chip {
                visible: card.open && card.context >= 0
                text: qsTr("context %1%").arg(Math.round(card.context))
                tint: card.context >= 90 ? Ui.bad : card.context >= 75 ? Ui.warn : Ui.dim
            }
            Chip { visible: card.open && card.cost > 0; text: qsTr("≈ $%1").arg(card.cost.toFixed(2)) }
        }
        // nearly full: Claude will soon sum the conversation up
        Text {
            visible: card.context >= 85
            Layout.fillWidth: true
            text: qsTr("Its memory is nearly full: Claude will summarize the conversation soon.")
            color: Ui.warn; font.pixelSize: Ui.small; wrapMode: Text.Wrap
        }

        // the tasks it set itself
        ColumnLayout {
            visible: card.open && card.tasks.length > 0
            Layout.fillWidth: true
            spacing: 3
            Text { text: qsTr("Tasks"); color: Ui.dim; font.pixelSize: Ui.px(10); font.weight: Font.DemiBold }
            Repeater {
                model: card.open ? card.tasks : []
                RowLayout {
                    id: task
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 8
                    Rectangle {
                        implicitWidth: 14; implicitHeight: 14; radius: 7
                        color: task.modelData.status === "completed" ? Ui.good : "transparent"
                        border.width: task.modelData.status === "completed" ? 0 : 1.5
                        border.color: task.modelData.status === "in_progress" ? Ui.info : Ui.faint
                        Icon { visible: task.modelData.status === "completed"; anchors.centerIn: parent; path: Ui.icons.check; size: 10; stroke: 2.6; tint: Ui.accentInk }
                    }
                    Text {
                        horizontalAlignment: Text.AlignLeft
                        Layout.fillWidth: true
                        text: task.modelData.text
                        color: task.modelData.status === "in_progress" ? Ui.text : Ui.dim
                        font.pixelSize: Ui.small
                        font.strikeout: task.modelData.status === "completed"
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                    }
                }
            }
        }

        // the agents it sent off
        ColumnLayout {
            visible: card.open && card.subagents.length > 0
            Layout.fillWidth: true
            spacing: 3
            Text { text: qsTr("Sub-agents"); color: Ui.dim; font.pixelSize: Ui.px(10); font.weight: Font.DemiBold }
            Repeater {
                model: card.open ? card.subagents : []
                RowLayout {
                    id: helper
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 8
                    Rectangle { implicitWidth: 7; implicitHeight: 7; radius: 3.5; color: helper.modelData.running ? Ui.info : Ui.good }
                    Text { text: helper.modelData.type; color: Ui.text; font.pixelSize: Ui.small }
                    Text {
                        horizontalAlignment: Text.AlignLeft
                        Layout.fillWidth: true
                        text: helper.modelData.text || ""
                        color: Ui.dim; font.pixelSize: Ui.small; elide: Text.ElideRight; textFormat: Text.PlainText
                    }
                    Text { text: helper.modelData.running ? qsTr("working") : qsTr("done"); color: Ui.faint; font.pixelSize: Ui.px(10) }
                }
            }
        }

        // ------------------------------------------------ unfolded
        // what you asked
        Rectangle {
            visible: card.open && card.prompt.length > 0
            Layout.fillWidth: true
            implicitHeight: askCol.implicitHeight + 16
            radius: Ui.r(10)
            color: Qt.rgba(Ui.accent.r, Ui.accent.g, Ui.accent.b, 0.05)
            Rectangle { width: 3; height: parent.height - 12; y: 6; x: Ui.rtl ? parent.width - width : 0; radius: 1.5; color: Ui.accent }
            ColumnLayout {
                id: askCol
                x: 14; y: 8
                width: parent.width - 24
                spacing: 3
                Text { text: qsTr("You asked"); color: Ui.accent; font.pixelSize: Ui.px(10); font.weight: Font.DemiBold }
                Text {
                    horizontalAlignment: Text.AlignLeft
                    Layout.fillWidth: true
                    text: card.prompt
                    color: Ui.text
                    font.pixelSize: Ui.small
                    wrapMode: Text.Wrap
                    maximumLineCount: 5
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                }
            }
        }

        // Claude's answer
        Rectangle {
            visible: card.open && card.lastMessage.length > 0
            Layout.fillWidth: true
            implicitHeight: ansCol.implicitHeight + 16
            radius: Ui.r(10)
            color: Ui.well
            Rectangle { width: 3; height: parent.height - 12; y: 6; x: Ui.rtl ? parent.width - width : 0; radius: 1.5; color: Ui.good }
            ColumnLayout {
                id: ansCol
                x: 14; y: 8
                width: parent.width - 24
                spacing: 3
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: qsTr("%1 answered").arg(card.agentName); color: Ui.good; font.pixelSize: Ui.px(10); font.weight: Font.DemiBold; Layout.fillWidth: true }
                    InstinctButton {
                        payload: (card.project ? card.project + " — " : "") + qsTr("I asked: ") + card.prompt + "\n\n" + card.lastMessage
                                 + (card.files.length ? "\n\n" + qsTr("Files changed: ") + card.files.map(f => f.file).join(", ") : "")
                    }
                }
                // Folded to a few lines; the whole answer, to select and copy, on demand.
                // (Markdown neither elides nor counts lines, so the fold is a clip.)
                Item {
                    Layout.fillWidth: true
                    implicitHeight: card.wholeAnswer ? answer.implicitHeight : Math.min(150, answer.implicitHeight)
                    clip: true
                    TextEdit {
                        id: answer
                        width: parent.width
                        readOnly: true
                        selectByMouse: true
                        text: card.open ? card.lastMessage : ""
                        color: Ui.text
                        selectionColor: Ui.info
                        font.pixelSize: Ui.small
                        wrapMode: TextEdit.Wrap
                        textFormat: TextEdit.MarkdownText
                        onLinkActivated: (link) => { if (/^https?:/.test(link)) Qt.openUrlExternally(link) }
                    }
                }
                Text {
                    horizontalAlignment: Text.AlignLeft
                    visible: answer.implicitHeight > 150
                    text: card.wholeAnswer ? qsTr("Show less") : qsTr("Show the whole answer")
                    color: wholeHover.hovered ? Ui.text : Ui.info
                    font.pixelSize: Ui.px(10)
                    HoverHandler { id: wholeHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: card.wholeAnswer = !card.wholeAnswer }
                }
            }
        }

        // ---- write to it: now if it listens, at the end of its turn if it works
        ColumnLayout {
            visible: card.open && card.url.length === 0
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: card.queued
                RowLayout {
                    id: wait
                    required property string modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 6
                    Text { text: qsTr("Next:"); color: Ui.info; font.pixelSize: Ui.small }
                    Text { Layout.fillWidth: true; text: wait.modelData; color: Ui.text; font.pixelSize: Ui.small; elide: Text.ElideRight; textFormat: Text.PlainText }
                    IconButton { size: 20; iconSize: 10; filled: false; icon: Ui.icons.close; tip: qsTr("Don't send it"); onClicked: hub.unqueue(card.sessionId, wait.index) }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Field {
                    id: reply
                    Layout.fillWidth: true
                    placeholder: card.busy ? qsTr("Message for the end of this turn…") : qsTr("Write to this session…")
                    onAccepted: if (card.tell(text)) { sounds.play("send"); text = "" }
                }
                IconButton { icon: Ui.icons.send; tip: qsTr("Send"); onClicked: reply.accepted() }
            }
            RowLayout {
                visible: card.told.length > 0 || card.listening
                Layout.fillWidth: true
                Text {
                    horizontalAlignment: Text.AlignLeft
                    Layout.fillWidth: true
                    text: card.told || qsTr("It listens to you here; its terminal waits.")
                    color: card.told ? Ui.good : Ui.faint
                    font.pixelSize: Ui.px(10); elide: Text.ElideRight
                }
                PillButton { visible: card.listening; implicitHeight: 22; text: qsTr("Give the terminal back"); textColor: Ui.dim; onClicked: hub.stopListening(card.sessionId) }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                PillButton { visible: card.host.length === 0 && card.cwd.length > 0; implicitHeight: 24; text: qsTr("Review the changes"); textColor: Ui.info; onClicked: card.reviewRequested(card.cwd, card.sessionId) }
                PillButton { visible: card.host.length === 0; implicitHeight: 24; text: qsTr("Talk about it in the chat"); textColor: Ui.info; onClicked: card.chatRequested(card.sessionId) }
            }
        }

        // files changed
        ColumnLayout {
            visible: card.open && card.files.length > 0
            Layout.fillWidth: true
            spacing: 4
            Text { text: qsTr("Files changed"); color: Ui.dim; font.pixelSize: Ui.px(10); font.weight: Font.DemiBold }
            Repeater {
                model: card.open ? card.files : []
                delegate: ColumnLayout {
                    id: fileRow
                    required property var modelData
                    readonly property bool shown: card.openFile === modelData.path
                    Layout.fillWidth: true
                    spacing: 4
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 28
                        radius: Ui.r(7)
                        color: fileHover.hovered || fileRow.shown ? Ui.cardHover : Ui.well
                        HoverHandler { id: fileHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: card.openFile = fileRow.shown ? "" : fileRow.modelData.path }
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 8
                            Icon { path: fileRow.shown ? Ui.icons.chevronDown : Ui.icons.chevronRight; tint: Ui.faint; size: 12 }
                            Text {
                                horizontalAlignment: Text.AlignLeft
                                Layout.fillWidth: true
                                text: fileRow.modelData.file
                                color: Ui.text
                                font.pixelSize: Ui.small
                                font.family: Ui.mono
                                elide: Text.ElideMiddle
                            }
                            Text {
                                horizontalAlignment: Text.AlignLeft
                                visible: fileRow.modelData.edits > 1
                                text: fileRow.modelData.edits === 1 ? qsTr("1 edit") : fileRow.modelData.edits === 2 ? qsTr("2 edits") : qsTr("%n edits", "", fileRow.modelData.edits)
                                color: Ui.faint
                                font.pixelSize: Ui.px(10)
                            }
                            Text {
                                horizontalAlignment: Text.AlignLeft
                                textFormat: Text.StyledText
                                text: "<font color='" + Ui.hex(Ui.good) + "'>+" + fileRow.modelData.added + "</font>  <font color='" + Ui.hex(Ui.bad) + "'>−" + fileRow.modelData.removed + "</font>"
                                font.pixelSize: Ui.small
                                font.family: Ui.mono
                            }
                        }
                    }
                    DiffView {
                        visible: fileRow.shown
                        Layout.fillWidth: true
                        lines: fileRow.shown ? fileRow.modelData.lines : []
                    }
                }
            }
        }

        // steps
        ColumnLayout {
            visible: card.open && card.steps.length > 0
            Layout.fillWidth: true
            spacing: 2
            RowLayout {
                Layout.fillWidth: true
                Text { text: qsTr("Steps"); color: Ui.dim; font.pixelSize: Ui.px(10); font.weight: Font.DemiBold; Layout.fillWidth: true }
                Text {
                    horizontalAlignment: Text.AlignLeft
                    visible: card.steps.length > 6
                    text: card.allSteps ? qsTr("Show fewer") : qsTr("Show all %1").arg(card.steps.length)
                    color: moreHover.hovered ? Ui.text : Ui.info
                    font.pixelSize: Ui.px(10)
                    HoverHandler { id: moreHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: card.allSteps = !card.allSteps }
                }
            }
            Repeater {
                model: card.open ? card.shownSteps : []
                delegate: RowLayout {
                    id: stepRow
                    required property var modelData
                    required property int index
                    readonly property var t: card.tag(modelData.icon, modelData.kind)
                    Layout.fillWidth: true
                    spacing: 8
                    // timeline rail
                    Item {
                        implicitWidth: 10
                        implicitHeight: 24
                        Rectangle { x: 4; width: 2; height: parent.height; color: Ui.line; visible: stepRow.index < card.shownSteps.length - 1; y: 12 }
                        Rectangle { x: 1; y: 8; width: 8; height: 8; radius: 4; color: stepRow.t.c }
                    }
                    Rectangle {
                        implicitWidth: Math.max(44, tagText.implicitWidth + 12)
                        implicitHeight: 18
                        radius: Ui.r(5)
                        color: Qt.rgba(Qt.color(stepRow.t.c).r, Qt.color(stepRow.t.c).g, Qt.color(stepRow.t.c).b, 0.16)
                        Text { id: tagText; anchors.centerIn: parent; text: stepRow.t.t; color: stepRow.t.c; font.pixelSize: Ui.px(10); font.weight: Font.DemiBold }
                    }
                    Text {
                        horizontalAlignment: Text.AlignLeft
                        Layout.fillWidth: true
                        text: stepRow.modelData.text
                        color: stepRow.modelData.kind === "prompt" ? Ui.text : Ui.dim
                        font.pixelSize: Ui.small
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                    }
                    Text { text: Ui.ago(stepRow.modelData.at); color: Ui.faint; font.pixelSize: Ui.px(10) }
                }
            }
        }
    }
}
