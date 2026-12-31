import QtQuick
import QtQuick.Layouts
import QtQuick.Window

// The first minutes with Nilo: connect Claude Code, turn on what you want,
// learn the keys. Everything here is in Settings too.
Window {
    id: win
    contentItem.LayoutMirroring.enabled: Ui.rtl
    contentItem.LayoutMirroring.childrenInherit: true
    title: qsTr("Welcome to Nilo")
    width: 620; height: 500
    minimumWidth: 520; minimumHeight: 440
    color: Ui.islandLow
    property int step: 0
    readonly property int last: 3
    transientParent: null
    signal connectRequested()

    // Shown once: left open behind other windows, it mustn't come back at each start.
    function open() { options.welcomed = true; step = 0; show(); raise(); requestActivate() }
    TitleBar {}
    Shortcut { sequences: ["Escape"]; onActivated: win.close() }

    component Line: RowLayout {
        id: line
        property string icon
        property string title
        property string text
        default property alias controls: box.data
        Layout.fillWidth: true
        spacing: 14
        Icon { path: line.icon; size: 20; tint: Ui.accent }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text { Layout.fillWidth: true; text: line.title; color: Ui.text; font.pixelSize: Ui.body + 1; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
            Text { Layout.fillWidth: true; visible: text.length > 0; text: line.text; color: Ui.dim; font.pixelSize: Ui.body; wrapMode: Text.Wrap }
        }
        RowLayout { id: box; spacing: 6 }
    }

    Pattern {
        anchors.fill: parent
        visible: kind !== "none" && kind !== "zellige"
        lamp: Qt.point(70, 70)
        strength: Ui.look.patternStrength * 0.6
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 32
        spacing: 28

        RowLayout {
            Layout.fillWidth: true
            spacing: 18
            Mascot { size: 64; alive: win.active; mood: win.step === win.last ? "happy" : "idle"; head: Ui.headFor(shell.head, false); outfit: Ui.outfitChoice(shell.outfit) }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                Text {
                    Layout.fillWidth: true
                    text: [qsTr("Hello, I'm Nilo"), qsTr("Speak instead of typing"), qsTr("Even from the sofa"), qsTr("The keys worth knowing")][win.step]
                    color: Ui.text; font.pixelSize: Ui.px(24); font.weight: Font.Bold; wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    text: [qsTr("I live at the top of your screen and follow Claude Code for you."), qsTr("Your voice stays on this computer."),
                           qsTr("Your phone can answer Claude when you're away."), qsTr("They work from any app.")][win.step]
                    color: Ui.dim; font.pixelSize: Ui.title; font.family: Ui.headFont; wrapMode: Text.Wrap
                }
            }
        }

        ColumnLayout {
            visible: win.step === 0
            Layout.fillWidth: true
            spacing: 16
            Line {
                icon: Ui.icons.terminal; title: qsTr("Connect Claude Code")
                text: installer.installed ? qsTr("Connected: your sessions show up by themselves.") : qsTr("You'll see every change before it's written.")
                PillButton { visible: !installer.installed; text: qsTr("Connect…"); primary: true; tint: Ui.accent; onClicked: { installer.prepare(true, installer.coucouHooks, true); win.connectRequested() } }
                Icon { visible: installer.installed; path: Ui.icons.check; tint: Ui.good; size: 20 }
            }
            Line { icon: Ui.icons.shield; title: qsTr("Hold the button for risky requests"); text: qsTr("Deleting, publishing, running as administrator: a slip can't allow them."); Toggle { on: options.holdRisky; onToggled: (v) => options.holdRisky = v } }
        }
        ColumnLayout {
            visible: win.step === 1
            Layout.fillWidth: true
            spacing: 16
            Line {
                icon: Ui.icons.mic; title: qsTr("Dictation"); text: qsTr("Hold the key, speak, let go: the words land where you were typing.")
                Toggle { on: dictation.enabled; onToggled: (v) => dictation.enabled = v }
            }
            Line {
                visible: dictation.enabled
                icon: Ui.icons.down; title: qsTr("The voice model"); text: dictation.speech.modelPresent ? qsTr("Ready.") : qsTr("About 640 MB, once.")
                PillButton { visible: !dictation.speech.modelPresent; text: qsTr("Download"); onClicked: dictation.speech.download() }
            }
        }
        ColumnLayout {
            visible: win.step === 2
            Layout.fillWidth: true
            spacing: 16
            Line {
                icon: Ui.icons.chat; title: qsTr("The Nilo app for Android"); text: qsTr("Pair it by scanning a code in Settings → Claude Code.")
                Toggle { on: companion.enabled; onToggled: (v) => companion.enabled = v }
            }
            Line { icon: Ui.icons.today; title: qsTr("Calendar reminders"); text: qsTr("Add your calendar's private link in Settings → Widgets.") }
        }
        GridLayout {
            visible: win.step === 3
            columns: 2
            columnSpacing: 16; rowSpacing: 10
            Repeater {
                model: [[shell.metaKey + " + Alt + " + shell.allowKey, qsTr("Allow the request at the top")], [shell.metaKey + " + Alt + " + shell.denyKey, qsTr("Deny it")],
                        [shell.metaKey + " + Alt + P", qsTr("Do anything by name")], [shell.metaKey + " + Alt + A", qsTr("Ask Claude about the selected text")],
                        [shell.metaKey + " + Alt + E", qsTr("Rewrite the selected text by voice")], [shell.metaKey + " + Alt + V", qsTr("Voice note")]]
                delegate: Text {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    textFormat: Text.StyledText
                    text: "<b>" + modelData[0] + "</b><br>" + modelData[1]
                    color: Ui.text; font.pixelSize: Ui.body; lineHeight: 1.2; wrapMode: Text.Wrap
                }
            }
        }

        Item { Layout.fillHeight: true }
        RowLayout {
            Layout.fillWidth: true
            Row {
                spacing: 6
                Repeater {
                    model: win.last + 1
                    Rectangle { required property int index; width: index === win.step ? 18 : 7; height: 7; radius: 3.5; color: index === win.step ? Ui.accent : Ui.line }
                }
            }
            Item { Layout.fillWidth: true }
            PillButton { visible: win.step > 0; text: qsTr("Back"); onClicked: win.step -= 1 }
            PillButton { text: win.step === win.last ? qsTr("Let's go") : qsTr("Next"); primary: true; tint: Ui.accent; onClicked: win.step === win.last ? win.close() : win.step += 1 }
        }
    }
}
