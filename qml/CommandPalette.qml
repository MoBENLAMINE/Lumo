import QtQuick
import QtQuick.Layouts

// Type what you want: a page, a session, a tool, "tea 5", or a question for
// Claude. Up and Down pick, Enter does it.
ColumnLayout {
    id: pane
    property bool live: false
    property Timers timers
    property int current: 0
    signal pageRequested(string name)
    signal settingsRequested(int page)
    signal askRequested(string text)
    signal newSessionRequested()
    signal done()
    spacing: 6

    onLiveChanged: if (live) { field.text = ""; current = 0; Qt.callLater(field.edit) }

    function plain(s) { return String(s).normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase() }
    readonly property var commands: {
        if (!live) return []
        const page = (icon, label, id) => ({ icon: icon, label: label, hint: qsTr("Page"), run: () => pane.pageRequested(id), stays: true })
        const act = (icon, label, run) => ({ icon: icon, label: label, hint: "", run: run })
        const set = (label, n) => ({ icon: Ui.icons.gear, label: label, hint: qsTr("Settings"), run: () => pane.settingsRequested(n), stays: true })
        const out = []
        for (let i = 0; i < hub.sessions.count; i++) {
            const s = hub.sessions.row(i)
            out.push({ icon: Ui.icons.terminal, label: s.project || s.agentName, hint: s.status === "working" ? s.activity : qsTr("Session"), run: () => s.url ? Qt.openUrlExternally(s.url) : agentSessions.focus(s.sessionId) })
        }
        return out.concat([
            { icon: Ui.icons.plus, label: qsTr("New Claude Code session"), hint: "", run: () => pane.newSessionRequested(), stays: true },
            page(Ui.icons.agents, qsTr("Agents"), "agents"), page(Ui.icons.chat, qsTr("Chat"), "chat"), page(Ui.icons.music, qsTr("Music"), "media"),
            page(Ui.icons.today, qsTr("Today"), "today"), page(Ui.icons.sliders, qsTr("Controls"), "controls"),
            page(Ui.icons.system, qsTr("System"), "system"), page(Ui.icons.tools, qsTr("Tools"), "tools"),
            act(Ui.icons.camera, qsTr("Screenshot"), () => tools.screenshot()),
            act(Ui.icons.picker, qsTr("Pick a color"), () => tools.pickColor()),
            act(Ui.icons.scan, qsTr("Copy text from the screen"), () => ocr.capture()),
            act(Ui.icons.mic, qsTr("Dictate"), () => dictation.toggle()),
            act(Ui.icons.note, qsTr("Voice note"), () => dictation.note()),
            act(Ui.icons.coffee, power.keepAwake ? qsTr("Let the computer sleep") : qsTr("Keep the computer awake"), () => power.keepAwake = !power.keepAwake),
            act(Ui.icons.focus, timers.focusActive ? qsTr("Stop focusing") : qsTr("Start focusing"), () => timers.focusActive ? timers.stopFocus() : timers.startFocus()),
            act(sounds.muted ? Ui.icons.volume : Ui.icons.volumeOff, sounds.muted ? qsTr("Turn sounds on") : qsTr("Turn sounds off"), () => sounds.muted = !sounds.muted),
            act(Ui.icons.music, music.playing ? qsTr("Pause the music") : qsTr("Play the music"), () => music.playPause()),
            act(Ui.icons.lock, qsTr("Lock the screen"), () => power.lock()),
            set(qsTr("General settings"), 0), set(qsTr("Widget settings"), 1), set(qsTr("Dictation settings"), 2), set(qsTr("Claude Code settings"), 3),
            set(qsTr("Agent settings"), 6), set(qsTr("Island and reading settings"), 7), set(qsTr("Updates and diagnostic"), 8)
        ])
    }
    readonly property var results: {
        const q = field.text.trim()
        if (!q.length) return commands.slice(0, 9)
        const words = plain(q).split(/\s+/)
        const out = commands.filter(c => { const h = plain(c.label + " " + c.hint); return words.every(w => h.indexOf(w) >= 0) }).slice(0, 7)
        // "tea 5", "5 min", "12 oven"
        const n = q.match(/(\d{1,3})\s*(min\w*|m)?\b/)
        if (n && Number(n[1]) > 0) {
            const name = q.replace(n[0], "").trim(), min = Number(n[1])
            out.unshift({ icon: Ui.icons.timer, label: name ? qsTr("Timer “%1”, %2 min").arg(name).arg(min) : qsTr("Timer, %1 min").arg(min), hint: "", run: () => timers.addNamed(name, min) })
        }
        out.push({ icon: Ui.icons.spark, label: qsTr("Ask Claude: %1").arg(q), hint: qsTr("Chat"), run: () => pane.askRequested(q), stays: true })
        return out
    }
    onResultsChanged: current = Math.min(current, Math.max(0, results.length - 1))
    function run(i) {
        const c = results[i]
        if (!c) return
        if (!c.stays) pane.done()
        c.run()
    }

    Field {
        id: field
        Layout.fillWidth: true
        multiline: false
        placeholder: qsTr("What do you want to do?")
        onInputTextChanged: pane.current = 0
        onAccepted: pane.run(pane.current)
        input.Keys.onUpPressed: pane.current = Math.max(0, pane.current - 1)
        input.Keys.onDownPressed: pane.current = Math.min(pane.results.length - 1, pane.current + 1)
    }
    Repeater {
        model: pane.results
        Rectangle {
            id: row
            required property var modelData
            required property int index
            Layout.fillWidth: true
            implicitHeight: 36
            radius: Ui.r(10)
            color: pane.current === index ? Ui.cardHover : "transparent"
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.label
            HoverHandler { cursorShape: Qt.PointingHandCursor; onHoveredChanged: if (hovered) pane.current = row.index }
            TapHandler { onTapped: pane.run(row.index) }
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10; anchors.rightMargin: 10
                spacing: 10
                Icon { path: row.modelData.icon; size: 16; tint: pane.current === row.index ? Ui.accent : Ui.dim }
                Text { Layout.fillWidth: true; text: row.modelData.label; color: Ui.text; font.pixelSize: Ui.body; elide: Text.ElideRight; textFormat: Text.PlainText }
                Text { Layout.maximumWidth: 180; text: row.modelData.hint; color: Ui.faint; font.pixelSize: Ui.small; elide: Text.ElideRight; textFormat: Text.PlainText }
            }
        }
    }
}
