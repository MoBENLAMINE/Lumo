import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Settings → Island and reading: the pages and their order, text size and
// contrast, reminders, and Lumo on the desktop.
ColumnLayout {
    id: page
    spacing: 26

    SetGroup {
        id: pages
        title: qsTr("Pages of the island")
        readonly property var names: ({ agents: qsTr("Agents"), chat: qsTr("Chat"), media: qsTr("Music"), today: qsTr("Today"), controls: qsTr("Controls"), system: qsTr("System"), tools: qsTr("Tools") })
        function move(i, by) {
            const list = Array.from(options.pages), j = i + by
            if (j < 0 || j >= list.length) return
            const x = list[i]; list[i] = list[j]; list[j] = x
            options.pages = list
        }
        Repeater {
            model: options.pages
            SetRow {
                required property string modelData
                required property int index
                title: pages.names[modelData] || modelData
                IconButton { size: 26; iconSize: 14; filled: false; icon: Ui.icons.chevronUp; tip: qsTr("Earlier"); opacity: index > 0 ? 1 : 0.3; onClicked: pages.move(index, -1) }
                IconButton { size: 26; iconSize: 14; filled: false; icon: Ui.icons.chevronDown; tip: qsTr("Later"); opacity: index < options.pages.length - 1 ? 1 : 0.3; onClicked: pages.move(index, 1) }
                Toggle {
                    // the island always has its agents
                    enabled: modelData !== "agents"
                    opacity: enabled ? 1 : 0.4
                    on: options.hiddenPages.indexOf(modelData) < 0
                    onToggled: (v) => options.hiddenPages = v ? options.hiddenPages.filter(p => p !== modelData) : options.hiddenPages.concat([modelData])
                }
            }
        }
    }

    SetGroup {
        title: qsTr("Reading")
        SetRow {
            title: qsTr("Text size")
            description: qsTr("In the island and in Settings.")
            Pick { implicitWidth: 140; choices: [{ id: 0.9, label: qsTr("Small") }, { id: 1, label: qsTr("Normal") }, { id: 1.15, label: qsTr("Large") }, { id: 1.3, label: qsTr("Very large") }]; value: options.textScale; onChosen: (v) => options.textScale = v }
        }
        SetRow { title: qsTr("High contrast"); description: qsTr("Brighter text and clearer edges."); Toggle { on: options.highContrast; onToggled: (v) => options.highContrast = v } }
    }

    SetGroup {
        title: qsTr("Reminders and quiet")
        SetRow {
            title: qsTr("Before an event")
            description: qsTr("From your calendar, with a button to join the call.")
            Pick { implicitWidth: 140; choices: [0, 5, 10, 15, 30].map(m => ({ id: m, label: m ? qsTr("%1 min before").arg(m) : qsTr("No reminder") })); value: options.remindMinutes; onChosen: (v) => options.remindMinutes = v }
        }
        SetRow { title: qsTr("Quiet"); description: qsTr("Only requests, reminders and timers get through; the rest waits. Focus sessions turn it on by themselves."); Toggle { on: options.focusMode; onToggled: (v) => options.focusMode = v } }
    }

    SetGroup {
        visible: shell.windows
        title: qsTr("Lumo on the desktop")
        SetRow { title: qsTr("Let Lumo out of the island"); description: qsTr("It stands above the taskbar, shows its mood and takes a few steps now and then. Drag it, click it to open the island, right-click to send it home."); Toggle { on: options.roam; onToggled: (v) => options.roam = v } }
    }
}
