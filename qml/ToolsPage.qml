import QtQuick
import QtQuick.Layouts

// Timer, stopwatch and focus; a color picker, a screenshot and keep awake;
// the shelf; and the session's lock, sleep, log out, restart and shut down
// (the last three are press-and-hold, so a slip can't end your session).
ColumnLayout {
    id: page
    property bool live: false
    property Timers timers
    property string clockTab: "timer"
    spacing: 10

    component Chip: Rectangle {
        id: chip
        property string icon
        property string text
        property bool on: false
        signal clicked()
        implicitHeight: 30
        implicitWidth: chipRow.implicitWidth + 22
        radius: Ui.rc(30)
        color: on ? Qt.rgba(Ui.accent.r, Ui.accent.g, Ui.accent.b, 0.22) : chipHover.hovered ? Ui.cardHover : Ui.line
        Row {
            id: chipRow
            anchors.centerIn: parent
            spacing: 6
            Icon { visible: chip.icon.length > 0; path: chip.icon; size: 14; tint: chip.on ? Ui.accent : Ui.text; anchors.verticalCenter: parent.verticalCenter }
            Text { text: chip.text; color: chip.on ? Ui.text : Ui.dim; font.pixelSize: Ui.small; font.weight: chip.on ? Font.DemiBold : Font.Normal; anchors.verticalCenter: parent.verticalCenter }
        }
        HoverHandler { id: chipHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: chip.clicked() }
    }

    // A round action that fires only after being held for a moment.
    component HoldAction: Item {
        id: hold
        property string icon
        property string label
        property bool needsHold: false
        signal fired()
        implicitWidth: 74
        implicitHeight: 64
        property real progress: 0
        NumberAnimation on progress {
            id: holdAnim
            running: false
            from: 0; to: 1; duration: 900
            onFinished: if (hold.progress >= 1) { hold.fired(); hold.progress = 0 }
        }
        Rectangle {
            id: disc
            anchors.horizontalCenter: parent.horizontalCenter
            width: 42; height: 42; radius: Ui.rc(42)
            color: holdHover.hovered ? Ui.cardHover : Ui.line
            Rectangle {
                anchors.fill: parent
                radius: Ui.rc(42)
                color: "transparent"
                border.width: 2
                border.color: Ui.bad
                opacity: hold.progress
            }
            Icon { anchors.centerIn: parent; path: hold.icon; size: 18; tint: hold.progress > 0 ? Ui.bad : Ui.text }
        }
        Text {
            anchors.top: disc.bottom; anchors.topMargin: 4
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: hold.label
            elide: Text.ElideRight
            color: Ui.dim
            font.pixelSize: Ui.px(10)
        }
        HoverHandler { id: holdHover; cursorShape: Qt.PointingHandCursor }
        TapHandler {
            onPressedChanged: {
                if (!hold.needsHold) { if (!pressed) hold.fired(); return }
                if (pressed) holdAnim.restart()
                else if (hold.progress < 1) { holdAnim.stop(); hold.progress = 0 }
            }
        }
        Tip { target: hold; shown: holdHover.hovered && hold.needsHold; above: true; fill: Ui.panel; fontSize: 11; text: qsTr("Hold to confirm") }
    }


    // ---- timer · stopwatch · focus
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: clockCol.implicitHeight + 24
        radius: Ui.r(14)
        border.width: Ui.edgeWidth
        border.color: Ui.edge
        color: Ui.card
        ColumnLayout {
            id: clockCol
            x: 12; y: 12
            width: parent.width - 24
            spacing: 10
            Row {
                spacing: 6
                Chip { icon: Ui.icons.timer; text: qsTr("Timer"); on: page.clockTab === "timer"; onClicked: page.clockTab = "timer" }
                Chip { icon: Ui.icons.stopwatch; text: qsTr("Stopwatch"); on: page.clockTab === "stopwatch"; onClicked: page.clockTab = "stopwatch" }
                Chip { icon: Ui.icons.focus; text: qsTr("Focus"); on: page.clockTab === "focus"; onClicked: page.clockTab = "focus" }
            }

            // timer
            RowLayout {
                visible: page.clockTab === "timer"
                Layout.fillWidth: true
                spacing: 8
                IconButton { icon: Ui.icons.minus; enabled: !page.timers.timerRunning; onClicked: page.timers.setTimer(page.timers.timerSet - 60) }
                Text {
                    text: page.timers.clock(page.timers.timerRemaining)
                    color: Ui.text; font.pixelSize: Ui.px(30); font.weight: Font.DemiBold
                    Layout.preferredWidth: 110; horizontalAlignment: Text.AlignHCenter
                }
                IconButton { icon: Ui.icons.plus; enabled: !page.timers.timerRunning; onClicked: page.timers.setTimer(page.timers.timerSet + 60) }
                Item { Layout.fillWidth: true }
                Repeater {
                    model: [1, 5, 15, 25]
                    Chip { required property int modelData; text: qsTr("%1 min").arg(modelData); onClicked: { page.timers.resetTimer(); page.timers.setTimer(modelData * 60) } }
                }
            }
            RowLayout {
                visible: page.clockTab === "timer"
                spacing: 8
                PillButton {
                    primary: true; tint: Ui.accent
                    text: page.timers.timerRunning ? qsTr("Pause") : qsTr("Start")
                    onClicked: page.timers.timerRunning ? page.timers.pauseTimer() : page.timers.startTimer()
                }
                PillButton { text: qsTr("Reset"); onClicked: page.timers.resetTimer() }
            }
            // more timers, each with a name; they go on after a restart
            RowLayout {
                visible: page.clockTab === "timer"
                Layout.fillWidth: true
                spacing: 8
                Field { id: timerName; Layout.fillWidth: true; multiline: false; placeholder: qsTr("Another timer: its name"); onAccepted: addTimer.clicked() }
                PillButton {
                    id: addTimer
                    text: qsTr("Start %1 min").arg(Math.round(page.timers.timerSet / 60))
                    enabledLook: page.timers.timerSet >= 60
                    onClicked: { page.timers.addNamed(timerName.text, Math.round(page.timers.timerSet / 60)); timerName.text = "" }
                }
            }
            Repeater {
                model: page.clockTab === "timer" ? page.timers.named : []
                RowLayout {
                    id: named
                    required property var modelData
                    readonly property int remains: Math.max(0, Math.ceil((modelData.end - page.timers.now) / 1000))
                    Layout.fillWidth: true
                    spacing: 10
                    Text { text: named.modelData.name; color: Ui.text; font.pixelSize: Ui.body; elide: Text.ElideRight; Layout.preferredWidth: 150; textFormat: Text.PlainText }
                    Rectangle {
                        Layout.fillWidth: true; implicitHeight: 4; radius: 2; color: Ui.line
                        Rectangle { width: parent.width * (1 - named.remains / Math.max(1, named.modelData.total)); height: 4; radius: 2; color: Ui.accent }
                    }
                    Text { text: page.timers.clock(named.remains); color: Ui.dim; font.pixelSize: Ui.body }
                    IconButton { size: 22; iconSize: 10; filled: false; icon: Ui.icons.close; tip: qsTr("Stop"); onClicked: page.timers.removeNamed(named.modelData.id) }
                }
            }

            // stopwatch
            Text {
                visible: page.clockTab === "stopwatch"
                text: page.timers.watchText(page.timers.watchRunning ? page.timers.now - page.timers.watchStart + page.timers.watchKept : page.timers.watchKept)
                color: Ui.text; font.pixelSize: Ui.px(30); font.weight: Font.DemiBold
            }
            RowLayout {
                visible: page.clockTab === "stopwatch"
                spacing: 8
                PillButton {
                    primary: true; tint: Ui.accent
                    text: page.timers.watchRunning ? qsTr("Pause") : qsTr("Start")
                    onClicked: page.timers.watchRunning ? page.timers.pauseWatch() : page.timers.startWatch()
                }
                PillButton { text: qsTr("Lap"); enabled: page.timers.watchRunning; onClicked: page.timers.lap() }
                PillButton { text: qsTr("Reset"); onClicked: page.timers.resetWatch() }
            }
            Flow {
                visible: page.clockTab === "stopwatch" && page.timers.laps.length > 0
                Layout.fillWidth: true
                spacing: 12
                Repeater {
                    model: page.timers.laps
                    Text {
                        required property int index
                        required property var modelData
                        text: qsTr("Lap %1").arg(page.timers.laps.length - index) + "  " + page.timers.watchText(modelData)
                        color: index === 0 ? Ui.text : Ui.dim
                        font.pixelSize: Ui.small
                    }
                }
            }

            // focus
            RowLayout {
                visible: page.clockTab === "focus"
                Layout.fillWidth: true
                spacing: 14
                Column {
                    Text {
                        text: page.timers.clock(page.timers.focusRemaining)
                        color: page.timers.onBreak ? Ui.good : Ui.text; font.pixelSize: Ui.px(30); font.weight: Font.DemiBold
                    }
                    Text {
                        text: !page.timers.focusActive ? qsTr("%1 min focus, %2 min break, %3 rounds").arg(page.timers.focusMinutes).arg(page.timers.breakMinutes).arg(page.timers.rounds)
                            : (page.timers.onBreak ? qsTr("Break") : qsTr("Focus")) + " · " + qsTr("round %1 of %2").arg(page.timers.round).arg(page.timers.rounds)
                        color: Ui.dim; font.pixelSize: Ui.small
                    }
                }
                Item { Layout.fillWidth: true }
                Column {
                    visible: !page.timers.focusActive
                    spacing: 4
                    Row {
                        spacing: 4
                        Text { text: qsTr("Focus"); color: Ui.dim; font.pixelSize: Ui.small; width: 54; anchors.verticalCenter: parent.verticalCenter }
                        IconButton { size: 22; iconSize: 12; icon: Ui.icons.minus; onClicked: page.timers.focusMinutes = Math.max(5, page.timers.focusMinutes - 5) }
                        IconButton { size: 22; iconSize: 12; icon: Ui.icons.plus; onClicked: { page.timers.focusMinutes = Math.min(120, page.timers.focusMinutes + 5); page.timers.focusLeft = page.timers.focusMinutes * 60 } }
                    }
                    Row {
                        spacing: 4
                        Text { text: qsTr("Break"); color: Ui.dim; font.pixelSize: Ui.small; width: 54; anchors.verticalCenter: parent.verticalCenter }
                        IconButton { size: 22; iconSize: 12; icon: Ui.icons.minus; onClicked: page.timers.breakMinutes = Math.max(1, page.timers.breakMinutes - 1) }
                        IconButton { size: 22; iconSize: 12; icon: Ui.icons.plus; onClicked: page.timers.breakMinutes = Math.min(30, page.timers.breakMinutes + 1) }
                    }
                }
            }
            RowLayout {
                visible: page.clockTab === "focus"
                spacing: 8
                PillButton {
                    primary: true; tint: Ui.accent
                    text: page.timers.focusRunning ? qsTr("Pause") : page.timers.focusActive ? qsTr("Resume") : qsTr("Start focus")
                    onClicked: page.timers.focusRunning ? page.timers.pauseFocus() : page.timers.startFocus()
                }
                PillButton { visible: page.timers.focusActive; text: qsTr("Stop"); onClicked: page.timers.stopFocus() }
            }
        }
    }

    // ---- quick tools
    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Tile { Layout.fillWidth: true; icon: Ui.icons.picker; label: qsTr("Color picker"); detail: tools.lastColor || qsTr("Copies the hex code"); onToggled: tools.pickColor() }
        Tile { Layout.fillWidth: true; icon: Ui.icons.camera; label: qsTr("Screenshot"); detail: qsTr("Pick a region"); onToggled: tools.screenshot() }
        Tile { Layout.fillWidth: true; icon: Ui.icons.coffee; label: qsTr("Keep awake"); detail: power.keepAwake ? qsTr("On") : qsTr("Off"); on: power.keepAwake; onToggled: power.keepAwake = !power.keepAwake }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Tile { Layout.fillWidth: true; Layout.preferredWidth: 100; icon: Ui.icons.scan; label: qsTr("Text in a picture"); detail: ocr.busy ? qsTr("Reading…") : ocr.available ? qsTr("Pick a region, get its text") : qsTr("Not available here"); available: ocr.available; onToggled: ocr.capture() }
        Tile { Layout.fillWidth: true; Layout.preferredWidth: 100; icon: Ui.icons.note; label: qsTr("Voice note"); detail: qsTr("Speak, it's written down"); onToggled: dictation.note() }
        Tile { Layout.fillWidth: true; Layout.preferredWidth: 100; icon: Ui.icons.bellOff; label: qsTr("Quiet"); detail: options.focusMode ? qsTr("Only requests get through") : qsTr("Off"); on: options.focusMode; onToggled: options.focusMode = !options.focusMode }
    }

    // ---- notes
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: notesCol.implicitHeight + 20
        radius: Ui.r(14)
        border.width: Ui.edgeWidth
        border.color: Ui.edge
        color: Ui.card
        ColumnLayout {
            id: notesCol
            property bool all: false
            x: 12; y: 10
            width: parent.width - 24
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Icon { path: Ui.icons.note; size: 14; tint: Ui.dim }
                Text { text: qsTr("Notes"); color: Ui.dim; font.pixelSize: Ui.small; Layout.fillWidth: true }
                PillButton { visible: dictation.notes.length > 3; implicitHeight: 22; text: notesCol.all ? qsTr("Show fewer") : qsTr("Show all %1").arg(dictation.notes.length); textColor: Ui.info; onClicked: notesCol.all = !notesCol.all }
            }
            Field { Layout.fillWidth: true; placeholder: qsTr("Write a note"); onAccepted: if (text.trim().length) { dictation.addNote(text); text = "" } }
            Repeater {
                model: notesCol.all ? dictation.notes : dictation.notes.slice(0, 3)
                RowLayout {
                    id: note
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 6
                    Text { Layout.fillWidth: true; text: note.modelData.text; color: Ui.text; font.pixelSize: Ui.body; wrapMode: Text.Wrap; maximumLineCount: 4; elide: Text.ElideRight; textFormat: Text.PlainText }
                    Text { text: Ui.ago(note.modelData.at); color: Ui.faint; font.pixelSize: Ui.px(10) }
                    IconButton { size: 24; iconSize: 13; filled: false; icon: Ui.icons.copy; tip: qsTr("Copy"); onClicked: shell.copyText(note.modelData.text) }
                    IconButton { size: 24; iconSize: 12; filled: false; icon: Ui.icons.trash; tint: Ui.faint; tip: qsTr("Delete"); onClicked: dictation.removeNote(note.index) }
                }
            }
        }
    }

    // ---- what you copied
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: copiedCol.implicitHeight + 20
        radius: Ui.r(14)
        border.width: Ui.edgeWidth
        border.color: Ui.edge
        color: Ui.card
        ColumnLayout {
            id: copiedCol
            x: 12; y: 10
            width: parent.width - 24
            spacing: 6
            RowLayout {
                Layout.fillWidth: true
                Icon { path: Ui.icons.copy; size: 14; tint: Ui.dim }
                Text { text: qsTr("Clipboard history"); color: Ui.dim; font.pixelSize: Ui.small; Layout.fillWidth: true }
                PillButton { visible: clipboard.items.length > 0; implicitHeight: 22; text: qsTr("Clear"); textColor: Ui.dim; onClicked: clipboard.clear() }
                Toggle { on: options.clipboardHistory; onToggled: (v) => options.clipboardHistory = v }
            }
            Text {
                visible: !options.clipboardHistory || clipboard.items.length === 0
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: options.clipboardHistory ? qsTr("The texts you copy will show up here.") : qsTr("Off. When it's on, the last texts you copied stay in memory until Lumo quits; what a password manager copies is left out.")
                color: Ui.faint; font.pixelSize: Ui.small
            }
            Repeater {
                model: clipboard.items.slice(0, 8)
                Rectangle {
                    id: copied
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    implicitHeight: 28
                    radius: Ui.r(8)
                    color: copiedHover.hovered ? Ui.cardHover : "transparent"
                    HoverHandler { id: copiedHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: clipboard.copy(copied.index) }
                    Text {
                        anchors.left: parent.left; anchors.leftMargin: 8
                        anchors.right: forgetIt.left; anchors.verticalCenter: parent.verticalCenter
                        text: copied.modelData.text.replace(/\s+/g, " ").slice(0, 200)
                        color: Ui.text; font.pixelSize: Ui.small; elide: Text.ElideRight; textFormat: Text.PlainText
                    }
                    IconButton { id: forgetIt; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; size: 22; iconSize: 10; filled: false; icon: Ui.icons.close; tint: Ui.faint; tip: qsTr("Forget"); onClicked: clipboard.remove(copied.index) }
                }
            }
        }
    }

    // ---- the shelf
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: shelfCol.implicitHeight + 20
        radius: Ui.r(14)
        border.width: Ui.edgeWidth
        border.color: Ui.edge
        color: Ui.card
        ColumnLayout {
            id: shelfCol
            x: 12; y: 10
            width: parent.width - 24
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Icon { path: Ui.icons.shelf; size: 14; tint: Ui.dim }
                Text { text: qsTr("Shelf"); color: Ui.dim; font.pixelSize: Ui.small; Layout.fillWidth: true }
                Text {
                    visible: tools.shelf.length > 0
                    text: qsTr("Clear")
                    color: clearHover.hovered ? Ui.text : Ui.faint
                    font.pixelSize: Ui.small
                    HoverHandler { id: clearHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: tools.clearShelf() }
                }
            }
            Text {
                visible: tools.shelf.length === 0
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("Drop files or text on the island to keep them here. Drag them out again to drop them anywhere, or click one to copy it.")
                color: Ui.faint
                font.pixelSize: Ui.small
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: tools.shelf
                    Rectangle {
                        id: item
                        required property int index
                        required property var modelData
                        width: 100; height: 76; radius: Ui.r(10)
                        color: itemHover.hovered ? Ui.cardHover : Ui.line
                        clip: true
                        Image {
                            anchors.fill: parent
                            visible: item.modelData.isImage
                            source: item.modelData.isImage ? item.modelData.value : ""
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                            sourceSize: Qt.size(200, 152)
                            opacity: 0.85
                        }
                        Icon {
                            visible: !item.modelData.isImage
                            x: 10; y: 10
                            path: item.modelData.kind === "text" ? Ui.icons.note : item.modelData.isDir ? Ui.icons.folder : Ui.icons.file
                            size: 20; tint: Ui.dim
                        }
                        Rectangle {
                            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                            height: 24
                            color: Qt.rgba(0, 0, 0, item.modelData.isImage ? 0.55 : 0)
                            Text {
                                anchors.fill: parent; anchors.margins: 6
                                verticalAlignment: Text.AlignVCenter
                                text: item.modelData.name
                                elide: item.modelData.kind === "text" ? Text.ElideRight : Text.ElideMiddle
                                color: Ui.text
                                font.pixelSize: Ui.px(10)
                            }
                        }
                        IconButton {
                            visible: itemHover.hovered && item.modelData.isImage && ocr.available
                            anchors.left: parent.left; anchors.top: parent.top; anchors.margins: 4
                            size: 20; iconSize: 12
                            icon: Ui.icons.scan
                            tip: qsTr("Copy its text")
                            onClicked: ocr.readFile(item.modelData.value)
                        }
                        IconButton {
                            visible: itemHover.hovered
                            anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 4
                            size: 20; iconSize: 10
                            icon: Ui.icons.close
                            onClicked: tools.removeFromShelf(item.index)
                        }
                        HoverHandler { id: itemHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: tools.copyShelfItem(item.index) }
                        TapHandler { acceptedButtons: Qt.LeftButton; onDoubleTapped: tools.openShelfItem(item.index) }
                        // drag it out to drop it anywhere
                        Drag.active: dragHandler.active
                        Drag.dragType: Drag.Automatic
                        Drag.supportedActions: Qt.CopyAction
                        Drag.mimeData: item.modelData.kind === "file" ? { "text/uri-list": item.modelData.value } : { "text/plain": item.modelData.value }
                        DragHandler { id: dragHandler; target: null }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                visible: tools.shelf.length > 0
                Text { text: qsTr("Keep after restart"); color: Ui.dim; font.pixelSize: Ui.small; Layout.fillWidth: true }
                Toggle { on: tools.keepShelf; onToggled: (v) => tools.keepShelf = v }
            }
        }
    }

    // ---- session
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 84
        radius: Ui.r(14)
        border.width: Ui.edgeWidth
        border.color: Ui.edge
        color: Ui.card
        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 0
            HoldAction { Layout.fillWidth: true; icon: Ui.icons.lock; label: qsTr("Lock"); onFired: power.lock() }
            HoldAction { Layout.fillWidth: true; icon: Ui.icons.moon; label: qsTr("Sleep"); onFired: power.suspend() }
            HoldAction { Layout.fillWidth: true; icon: Ui.icons.logout; label: qsTr("Log out"); needsHold: true; onFired: power.logout() }
            HoldAction { Layout.fillWidth: true; icon: Ui.icons.restart; label: qsTr("Restart"); needsHold: true; onFired: power.reboot() }
            HoldAction { Layout.fillWidth: true; icon: Ui.icons.power; label: qsTr("Shut down"); needsHold: true; onFired: power.shutdown() }
        }
    }
}
