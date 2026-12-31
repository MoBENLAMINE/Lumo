import QtQuick
import QtQuick.Layouts

// Settings → Agents: how requests are answered, what Nilo tells you, how each
// project looks, your permission rules, automations, and other machines.
ColumnLayout {
    id: page
    spacing: 26

    SetGroup {
        title: qsTr("Requests")
        SetRow {
            title: qsTr("Hold to allow risky requests")
            description: qsTr("Deleting files, publishing, running as administrator: the button must be held, and the keyboard shortcut doesn't allow them.")
            Toggle { on: options.holdRisky; onToggled: (v) => options.holdRisky = v }
        }
        SetRow {
            title: qsTr("Time to answer in the island")
            description: qsTr("After that, Claude Code asks in its own terminal.")
            Pick { implicitWidth: 130; choices: [30, 60, 105, 180, 300, 540].map(s => ({ id: s, label: s < 60 ? qsTr("%1 s").arg(s) : s % 60 ? qsTr("%1 min %2").arg(Math.floor(s / 60)).arg(s % 60) : qsTr("%1 min").arg(s / 60) })); value: options.answerSeconds; onChosen: (v) => options.answerSeconds = v }
        }
        SetRow {
            title: qsTr("Listen after a session finishes")
            description: qsTr("For that long, your message from the island or the phone goes straight in. The terminal waits meanwhile.")
            Pick { implicitWidth: 130; choices: [0, 1, 5, 9].map(m => ({ id: m, label: m ? qsTr("%1 min").arg(m) : qsTr("Off") })); value: options.listenMinutes; onChosen: (v) => options.listenMinutes = v }
        }
    }

    SetGroup {
        title: qsTr("What Nilo tells you")
        SetRow { title: qsTr("When a session finishes"); description: qsTr("The project and the first words of the answer."); Toggle { on: options.doneNotices; onToggled: (v) => options.doneNotices = v } }
        SetRow { title: qsTr("When a plan limit gets close"); description: qsTr("At 80 and 95 %, and when it's back."); Toggle { on: options.quotaAlerts; onToggled: (v) => options.quotaAlerts = v } }
        SetRow { title: qsTr("Pull requests and their checks"); description: qsTr("On each session's card, with GitHub's gh command."); Toggle { on: options.pullRequests; onToggled: (v) => options.pullRequests = v } }
    }

    SetGroup {
        title: qsTr("Projects")
        footer: qsTr("A color, an outfit and a sound of its own, to tell your projects apart at a glance.")
        SetRow { visible: options.folders.length === 0; title: qsTr("No project yet"); description: qsTr("They show up here after their first session.") }
        Repeater {
            model: options.folders.slice(0, 12)
            SetRow {
                id: project
                required property string modelData
                readonly property var look: options.projectLooks[modelData] || ({})
                function set(key, value) { change({ [key]: value }) }
                // both halves at once: `head` stays, even empty, next to an outfit
                function wear(head, outfit) { change({ head: head || outfit ? head : undefined, outfit: outfit }) }
                function change(what) {
                    const all = Object.assign({}, options.projectLooks), mine = Object.assign({}, look, what)
                    for (const key in mine) if (mine[key] === undefined || (mine[key] === "" && key !== "head")) delete mine[key]
                    if (Object.keys(mine).length) all[modelData] = mine; else delete all[modelData]
                    options.projectLooks = all
                }
                wide: true
                title: modelData.split(/[\/\\]/).filter(s => s.length).pop() || modelData
                description: modelData
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Mascot { size: 26; alive: false; color: project.look.color || Ui.nilo; head: Ui.projectHead(project.look); outfit: Ui.outfitChoice(project.look.outfit || "") }
                    Repeater {
                        model: ["", "#D97757", "#7AA2F7", "#4FD1C5", "#B48CFF", "#FF8FB1", "#F5C451", "#3DD68C"]
                        Rectangle {
                            required property string modelData
                            implicitWidth: 20; implicitHeight: 20; radius: 10
                            color: modelData || Ui.line
                            border.width: (project.look.color || "") === modelData ? 2 : 0
                            border.color: Ui.text
                            Icon { visible: parent.modelData === ""; anchors.centerIn: parent; size: 10; path: Ui.icons.close; tint: Ui.dim }
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: project.set("color", parent.modelData) }
                        }
                    }
                    Item { Layout.fillWidth: true }
                    Pick { implicitWidth: 130; choices: page.pieces(Ui.heads, qsTr("Bare head")); value: Ui.projectHead(project.look); onChosen: (v) => project.wear(v, Ui.outfitChoice(project.look.outfit || "")) }
                    Pick { implicitWidth: 130; choices: page.pieces(Ui.outfits, qsTr("No outfit")); value: Ui.outfitChoice(project.look.outfit || ""); onChosen: (v) => project.wear(Ui.projectHead(project.look), v) }
                    Pick { implicitWidth: 130; choices: page.soundChoices; value: project.look.sound || ""; onChosen: (v) => { project.set("sound", v); sounds.play(v || "finish") } }
                }
            }
        }
    }
    // The pieces of the wardrobe you have, for a list.
    function pieces(list, none) { return [{ id: "", label: none }].concat(list.filter(o => o.id && o.id !== "auto" && (o.needs || 0) <= stats.finished())) }
    readonly property var soundChoices: [{ id: "", label: qsTr("Usual sound") }, { id: "finish", label: qsTr("Finished") }, { id: "done", label: qsTr("Chime") }, { id: "pop", label: qsTr("Pop") },
                                         { id: "giggle", label: qsTr("Giggle") }, { id: "love", label: qsTr("Love") }, { id: "wink", label: qsTr("Wink") }]

    SetGroup {
        title: qsTr("Permission rules")
        footer: qsTr("What Claude Code may do without asking, from its own settings files. Removing a rule makes it ask again.")
        Component.onCompleted: rules.read(options.folders)
        SetRow {
            title: rules.all.length === 2 ? qsTr("2 rules") : rules.all.length ? qsTr("%1 rules").arg(rules.all.length) : qsTr("No rule yet")
            description: qsTr("“Always” in a request adds one.")
            PillButton { text: qsTr("Refresh"); onClicked: rules.read(options.folders) }
        }
        Repeater {
            model: rules.all
            SetRow {
                required property var modelData
                title: modelData.rule
                description: (modelData.kind === "allow" ? qsTr("Allowed") : modelData.kind === "deny" ? qsTr("Refused") : qsTr("Asks every time")) + "  ·  " + modelData.where
                PillButton { text: qsTr("Remove"); textColor: Ui.bad; onClicked: rules.remove(modelData.file, modelData.kind, modelData.rule) }
            }
        }
        Connections { target: rules; function onNotice(text, ok) { rulesNote.text = text; rulesNote.color = ok ? Ui.good : Ui.bad } }
        Text { id: rulesNote; visible: text.length > 0; Layout.margins: 14; Layout.fillWidth: true; font.pixelSize: Ui.small; wrapMode: Text.Wrap }
    }

    SetGroup {
        id: auto
        title: qsTr("Automations")
        footer: qsTr("An automation can tell you something, play a sound, or send the session a message you wrote. None can allow a request.")
        readonly property var whens: [{ id: "finished", label: qsTr("a session finishes") }, { id: "failed", label: qsTr("a session fails") }, { id: "needs", label: qsTr("Claude needs you") },
                                      { id: "checksPassed", label: qsTr("the checks pass") }, { id: "checksFailed", label: qsTr("the checks fail") }]
        readonly property var thens: [{ id: "notice", label: qsTr("show a notice") }, { id: "sound", label: qsTr("play a sound") }, { id: "message", label: qsTr("write to the session") }]
        function change(i, values) { options.rulesets = options.rulesets.map((r, k) => k === i ? Object.assign({}, r, values) : r) }
        Repeater {
            model: options.rulesets
            SetRow {
                required property var modelData
                required property int index
                title: qsTr("When %1, %2").arg((auto.whens.find(w => w.id === modelData.when) || {}).label || "").arg((auto.thens.find(t => t.id === modelData.then) || {}).label || "")
                description: [modelData.project, modelData.text].filter(s => s && s.length).join("  ·  ")
                Toggle { on: modelData.on !== false; onToggled: (v) => auto.change(index, { on: v }) }
                IconButton { size: 26; iconSize: 13; filled: false; icon: Ui.icons.trash; tip: qsTr("Delete"); onClicked: options.rulesets = options.rulesets.filter((r, k) => k !== index) }
            }
        }
        SetRow {
            wide: true
            title: qsTr("New automation")
            RowLayout {
                spacing: 8
                Text { text: qsTr("When"); color: Ui.dim; font.pixelSize: Ui.body }
                Pick { id: when; implicitWidth: 190; choices: auto.whens; value: "finished"; onChosen: (v) => value = v }
                Pick { id: then; implicitWidth: 190; choices: auto.thens; value: "notice"; onChosen: (v) => value = v }
            }
            Field { id: onlyIn; Layout.fillWidth: true; multiline: false; placeholder: qsTr("Only in this project (its name; empty: all)") }
            Field { id: say; visible: then.value !== "sound"; Layout.fillWidth: true; placeholder: then.value === "message" ? qsTr("Your message, e.g. run the tests") : qsTr("What the notice says") }
            Pick { id: which; visible: then.value === "sound"; choices: page.soundChoices.slice(1); value: "done"; onChosen: (v) => { value = v; sounds.play(v) } }
            PillButton {
                Layout.alignment: Qt.AlignRight
                text: qsTr("Add"); primary: true; tint: Ui.accent
                enabledLook: then.value !== "message" || say.text.trim().length > 0
                onClicked: {
                    options.rulesets = options.rulesets.concat([{ when: when.value, project: onlyIn.text.trim(), then: then.value, text: then.value === "sound" ? which.value : say.text.trim(), on: true }])
                    onlyIn.text = ""; say.text = ""
                }
            }
        }
    }

    SetGroup {
        title: qsTr("Other machines")
        footer: qsTr("Claude Code on a server or in a virtual machine shows up here too, through your own SSH connection. Nothing is opened to the network.")
        SetRow {
            title: qsTr("Sessions over SSH")
            description: remoteAgents.enabled ? (remoteAgents.listening ? qsTr("Ready.") : qsTr("Its port is taken by another program.")) : qsTr("Off")
            Toggle { on: remoteAgents.enabled; onToggled: (v) => remoteAgents.enabled = v }
        }
        SetRow {
            visible: remoteAgents.enabled
            wide: true
            title: qsTr("Set a machine up")
            description: qsTr("Its name as ssh knows it. Nilo writes a script; you run it, once.")
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Field { id: host; Layout.fillWidth: true; multiline: false; placeholder: qsTr("me@server"); onAccepted: writeIt.clicked() }
                PillButton { id: writeIt; text: qsTr("Write the script"); onClicked: { script.path = remoteAgents.writeSetup(host.text.trim()); script.asked = true } }
            }
            Text {
                id: script
                property string path
                property bool asked: false
                visible: asked
                Layout.fillWidth: true
                wrapMode: Text.WrapAnywhere
                color: path ? Ui.text : Ui.bad
                font.pixelSize: Ui.small
                text: !path ? qsTr("That isn't a machine name.")
                    : qsTr("Run it in a terminal (Git Bash on Windows):") + "\nbash \"" + path + "\"\n\n" + qsTr("Then add this to ~/.ssh/config:") + "\n" + remoteAgents.sshConfig(host.text.trim())
            }
            PillButton { visible: script.asked && script.path.length > 0; text: qsTr("Copy the SSH settings"); onClicked: shell.copyText(remoteAgents.sshConfig(host.text.trim())) }
        }
    }
}
