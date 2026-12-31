import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A permission request (Allow / Deny / Always) or an AskUserQuestion.
Rectangle {
    id: card
    required property string requestId
    required property string agentColor
    required property string project
    required property string kind
    required property string tool
    required property string title
    required property string detail
    required property var questions
    required property bool canAlways
    // the file it would change, as a diff; and what makes it worth a second look
    required property var lines
    required property string risk
    required property string command
    // what "Always" would write down
    required property var rules
    required property var expiresAt
    // Its place in the list: the global shortcuts answer the one at the top.
    required property int index

    // question text -> label (single) or [labels] (multi)
    property var picks: ({})
    property bool live: true
    // Allowing something risky takes holding the button.
    readonly property bool hold: options.holdRisky && risk.length > 0
    property bool editing: false
    property bool explaining: false
    function riskText() {
        return ({ delete: qsTr("Deletes files for good"), admin: qsTr("Runs with administrator rights"), publish: qsTr("Sends work to other people"),
                  history: qsTr("Throws away changes or history"), force: qsTr("Forces its way past a safety check"),
                  download: qsTr("Downloads a script and runs it"), permissions: qsTr("Opens files to everyone on this computer"),
                  disk: qsTr("Writes straight to a disk"), database: qsTr("Deletes a database table"), power: qsTr("Turns this computer off"),
                  external: qsTr("Acts on a service outside this computer") })[risk] || qsTr("Worth a second look")
    }
    readonly property color kindColor: kind === "question" ? Ui.info : kind === "plan" ? Ui.accent : kind === "notice" ? Ui.dim : Ui.warn
    readonly property string kindIcon: kind === "question" ? Ui.icons.question : kind === "plan" ? Ui.icons.plan
                                     : kind === "notice" ? Ui.icons.terminal : Ui.icons.shield
    readonly property bool complete: {
        if (kind !== "question") return false
        for (let q of questions) {
            const p = picks[q.question]
            if (p === undefined || (Array.isArray(p) && p.length === 0)) return false
        }
        return questions.length > 0
    }

    function pick(q, label) {
        const next = Object.assign({}, picks)
        if (q.multiSelect) {
            const cur = (next[q.question] || []).slice()
            const i = cur.indexOf(label)
            if (i >= 0) cur.splice(i, 1); else cur.push(label)
            next[q.question] = cur
        } else {
            next[q.question] = label
        }
        picks = next
        others = Object.assign({}, others, { [q.question]: undefined })
        // A single one-choice question answers itself.
        if (questions.length === 1 && !q.multiSelect) hub.answer(requestId, picks)
    }
    // An answer in your own words, for a question: it takes the place of the choices,
    // or joins them when several are allowed.
    property var others: ({})
    function answerFreely(q, text) {
        text = text.trim()
        const next = Object.assign({}, picks), before = others[q.question]
        if (q.multiSelect) {
            const cur = (next[q.question] || []).filter(l => l !== before)
            if (text) cur.push(text)
            next[q.question] = cur
        } else if (text) next[q.question] = text
        else if (next[q.question] === before) delete next[q.question]
        others = Object.assign({}, others, { [q.question]: text || undefined })
        picks = next
    }
    function picked(q, label) {
        const p = picks[q.question]
        return Array.isArray(p) ? p.indexOf(label) >= 0 : p === label
    }

    width: ListView.view ? ListView.view.width : 400
    implicitHeight: col.implicitHeight + 24
    radius: Ui.r(14)
    color: Ui.tone("waiting")
    border.width: Math.max(1, Ui.edgeWidth)
    border.color: Qt.rgba(Ui.warn.r, Ui.warn.g, Ui.warn.b, 0.3 + 0.4 * waiting.value)
    clip: true

    // An accent strip down the left edge: a request, not a session.
    Rectangle {
        width: 3
        height: parent.height - 24
        x: Ui.rtl ? parent.width - width : 0
        y: 12
        radius: 1.5
        color: card.kindColor
    }

    // gentle glow pulse while waiting
    Pulse { id: waiting; running: card.live; period: 2200 }

    ColumnLayout {
        id: col
        x: 16; y: 12
        width: parent.width - 30
        spacing: 10

        RowLayout {
            spacing: 8
            Rectangle {
                implicitWidth: 26; implicitHeight: 26; radius: Ui.rc(26)
                color: Qt.rgba(card.kindColor.r, card.kindColor.g, card.kindColor.b, 0.16)
                Icon { anchors.centerIn: parent; size: 15; path: card.kindIcon; tint: card.kindColor }
            }
            Rectangle { width: 7; height: 7; radius: 3.5; color: card.agentColor }
            Text { text: card.project; color: Ui.dim; font.pixelSize: Ui.small; visible: card.project.length > 0 }
            Item { Layout.fillWidth: true }
            Rectangle {
                visible: card.tool.length > 0
                implicitWidth: toolText.implicitWidth + 12
                implicitHeight: 20
                radius: Ui.r(5)
                color: Ui.well
                border.color: Ui.line
                Text { id: toolText; anchors.centerIn: parent; text: card.tool; color: Ui.dim; font.pixelSize: Ui.px(10); font.family: Ui.mono }
            }
        }

        // The time left to answer here, before the question goes to the terminal.
        Item {
            visible: card.expiresAt > 0 && card.kind !== "notice"
            Layout.fillWidth: true
            implicitHeight: 2
            Rectangle { anchors.fill: parent; radius: 1; color: Ui.line }
            Rectangle {
                id: left
                property real share: 1
                height: 2; radius: 1
                width: parent.width * share
                x: Ui.rtl ? parent.width - width : 0
                color: share < 0.2 ? Ui.warn : card.kindColor
                function read() { share = Math.max(0, Math.min(1, (card.expiresAt - Date.now()) / Math.max(1, hub.decisionMs))) }
                Component.onCompleted: read()
                Timer { running: card.live && card.expiresAt > 0; interval: 1000; repeat: true; triggeredOnStart: true; onTriggered: left.read() }
            }
        }

        // ---- worth a second look
        Rectangle {
            visible: card.risk.length > 0
            Layout.fillWidth: true
            implicitHeight: riskRow.implicitHeight + 14
            radius: Ui.r(8)
            color: Qt.rgba(Ui.bad.r, Ui.bad.g, Ui.bad.b, 0.14)
            RowLayout {
                id: riskRow
                x: 10; y: 7
                width: parent.width - 20
                spacing: 8
                Icon { path: Ui.icons.warning; size: 15; tint: Ui.bad }
                Text { text: card.riskText(); color: Ui.bad; font.pixelSize: Ui.small; font.weight: Font.DemiBold; Layout.fillWidth: true; wrapMode: Text.Wrap }
            }
        }

        Text {
            horizontalAlignment: Text.AlignLeft
            text: card.title
            color: Ui.text
            font.pixelSize: Ui.title; font.family: Ui.headFont
            font.weight: Font.DemiBold
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            visible: card.kind !== "question"
        }

        // ---- permission detail
        Rectangle {
            visible: card.kind !== "question" && card.kind !== "plan" && card.detail.length > 0 && !card.editing
                     && card.lines.length === 0
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(150, detailText.implicitHeight + 16)
            radius: Ui.r(8)
            color: Ui.well
            border.color: Ui.line
            clip: true
            Flickable {
                anchors.fill: parent
                anchors.margins: 8
                contentHeight: detailText.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                Column {
                    id: detailText
                    width: parent.width
                    spacing: 10
                    // a shell command always reads left to right, even under an Arabic description
                    readonly property int split: card.tool === "Bash" ? card.detail.lastIndexOf("\n\n") : -1
                    Text {
                        visible: text.length > 0
                        width: parent.width
                        text: card.tool === "Bash" ? (parent.split > 0 ? card.detail.substring(0, parent.split) : "") : card.detail
                        color: Ui.text
                        font.family: Ui.mono
                        font.pixelSize: Ui.px(12)
                        wrapMode: Text.WrapAnywhere
                        textFormat: Text.PlainText
                    }
                    Text {
                        visible: text.length > 0
                        width: parent.width
                        text: card.tool === "Bash" ? (parent.split > 0 ? card.detail.substring(parent.split + 2) : card.detail) : ""
                        horizontalAlignment: Ui.rtl ? Text.AlignRight : Text.AlignLeft
                        color: Ui.text
                        font.family: Ui.mono
                        font.pixelSize: Ui.px(12)
                        wrapMode: Text.WrapAnywhere
                        textFormat: Text.PlainText
                    }
                }
            }
        }

        // the change to a file, line by line
        DiffView {
            visible: card.kind === "permission" && card.lines.length > 0
            Layout.fillWidth: true
            maxHeight: 260
            lines: card.lines
        }
        // the command, to change before you allow it
        Field {
            id: commandField
            visible: card.editing
            Layout.fillWidth: true
            mono: true
            maxHeight: 180
            placeholder: qsTr("The command to run")
            onAccepted: if (!card.hold) hub.allowEdited(card.requestId, text)
        }
        // why not: Claude reads it and tries something else
        Field {
            id: reasonField
            visible: card.explaining
            Layout.fillWidth: true
            placeholder: qsTr("Tell Claude what to do instead")
            onAccepted: hub.deny(card.requestId, text)
        }
        Text {
            horizontalAlignment: Text.AlignLeft
            visible: card.kind === "permission" && card.canAlways && card.rules.length > 0
            Layout.fillWidth: true
            text: qsTr("“Always” adds: %1").arg(card.rules.join(", "))
            color: Ui.faint
            font.pixelSize: Ui.px(10)
            wrapMode: Text.WrapAnywhere
            maximumLineCount: 3
            elide: Text.ElideRight
            textFormat: Text.PlainText
        }

        Row {
            visible: card.kind === "permission"
            spacing: 14
            component Link: Text {
                id: link
                signal clicked()
                color: linkHover.hovered ? Ui.text : Ui.info
                font.pixelSize: Ui.small
                Accessible.role: Accessible.Button
                Accessible.name: text
                Accessible.onPressAction: clicked()
                HoverHandler { id: linkHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: link.clicked() }
            }
            Link {
                visible: card.command.length > 0
                text: card.editing ? qsTr("Keep the command as it is") : qsTr("Edit the command")
                onClicked: { card.editing = !card.editing; if (card.editing) { commandField.text = card.command; commandField.edit() } }
            }
            Link {
                text: card.explaining ? qsTr("Deny without a word") : qsTr("Deny with a note")
                onClicked: { card.explaining = !card.explaining; if (card.explaining) reasonField.edit() }
            }
            Link { text: qsTr("Answer in terminal"); onClicked: hub.replyInTerminal(card.requestId) }
        }
        RowLayout {
            visible: card.kind === "permission"
            Layout.fillWidth: true
            spacing: 8
            Text {
                visible: card.hold
                text: qsTr("Hold to allow")
                color: Ui.faint; font.pixelSize: Ui.small
            }
            Item { Layout.fillWidth: true }
            PillButton { text: qsTr("Deny"); tint: Ui.bad; textColor: Ui.bad; onClicked: hub.deny(card.requestId, card.explaining ? reasonField.text : "") }
            PillButton { text: qsTr("Always"); visible: card.canAlways && !card.editing && !card.hold; tint: Ui.good; textColor: Ui.good; onClicked: hub.always(card.requestId) }
            PillButton {
                visible: !card.hold
                text: card.editing ? qsTr("Allow the change") : qsTr("Allow"); primary: true; tint: Ui.good
                onClicked: card.editing ? hub.allowEdited(card.requestId, commandField.text) : hub.allow(card.requestId)
            }
            HoldButton {
                visible: card.hold
                text: card.editing ? qsTr("Allow the change") : qsTr("Allow"); tint: Ui.good; textColor: Ui.good
                onFired: card.editing ? hub.allowEdited(card.requestId, commandField.text) : hub.allow(card.requestId)
            }
        }
        // ---- a plan to approve
        Rectangle {
            visible: card.kind === "plan"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(300, planText.implicitHeight + 20)
            radius: Ui.r(10)
            color: Ui.well
            border.color: Ui.line
            clip: true
            Flickable {
                anchors.fill: parent
                anchors.margins: 10
                contentHeight: planText.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                TextEdit {
                    id: planText
                    width: parent.width
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    textFormat: TextEdit.MarkdownText
                    text: card.kind === "plan" ? card.detail : ""
                    color: Ui.text
                    font.pixelSize: Ui.small
                }
            }
        }
        Rectangle {
            visible: card.kind === "plan"
            Layout.fillWidth: true
            implicitHeight: 34
            radius: Ui.rc(34)
            color: Ui.well
            border.color: feedback.activeFocus ? Ui.accent : Ui.line
            TextField {
                id: feedback
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                placeholderText: qsTr("What should change? (optional, sent with “Keep planning”)")
                placeholderTextColor: Ui.faint
                color: Ui.text
                font.pixelSize: Ui.small
                background: null
                // The island only takes the keyboard when you type in it.
                TapHandler { onTapped: { shell.setKeyboard(true); feedback.forceActiveFocus() } }
                Keys.onReturnPressed: hub.keepPlanning(card.requestId, feedback.text)
            }
        }
        RowLayout {
            visible: card.kind === "plan"
            Layout.fillWidth: true
            spacing: 8
            PillButton { text: qsTr("Answer in terminal"); textColor: Ui.dim; onClicked: hub.replyInTerminal(card.requestId) }
            Item { Layout.fillWidth: true }
            PillButton { text: qsTr("Keep planning"); tint: Ui.warn; textColor: Ui.warn; onClicked: hub.keepPlanning(card.requestId, feedback.text) }
            PillButton { text: qsTr("Approve + auto-edit"); visible: card.canAlways; tint: Ui.good; textColor: Ui.good; onClicked: hub.always(card.requestId) }
            PillButton { text: qsTr("Approve"); primary: true; tint: Ui.good; onClicked: hub.allow(card.requestId) }
        }

        // The global shortcuts act on the card at the top.
        Row {
            visible: card.index === 0 && !card.hold && !card.editing && (card.kind === "permission" || card.kind === "plan")
            Layout.alignment: Qt.AlignRight
            spacing: 4
            opacity: 0.85
            Keycap { small: true; text: shell.metaKey }
            Keycap { small: true; text: "Alt" }
            Keycap { small: true; text: shell.allowKey }
            Text { anchors.verticalCenter: parent.verticalCenter; text: card.kind === "plan" ? qsTr("approve") : qsTr("allow"); color: Ui.faint; font.pixelSize: Ui.px(10); rightPadding: 8 }
            Keycap { small: true; text: shell.metaKey }
            Keycap { small: true; text: "Alt" }
            Keycap { small: true; text: shell.denyKey }
            Text { anchors.verticalCenter: parent.verticalCenter; text: card.kind === "plan" ? qsTr("keep planning") : qsTr("deny"); color: Ui.faint; font.pixelSize: Ui.px(10) }
        }

        RowLayout {
            visible: card.kind === "notice"
            Layout.fillWidth: true
            Text { text: qsTr("Answer it in the terminal."); color: Ui.dim; font.pixelSize: Ui.small; Layout.fillWidth: true }
            PillButton { text: qsTr("OK"); onClicked: hub.replyInTerminal(card.requestId) }
        }

        // ---- questions
        Repeater {
            model: card.kind === "question" ? card.questions : []
            delegate: ColumnLayout {
                id: qcol
                required property var modelData
                Layout.fillWidth: true
                spacing: 6
                Text {
                    text: (qcol.modelData.header ? qcol.modelData.header + " · " : "") + qcol.modelData.question
                    color: Ui.text
                    font.pixelSize: Ui.body
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                Text {
                    visible: qcol.modelData.multiSelect
                    text: qsTr("Pick one or more")
                    color: Ui.faint
                    font.pixelSize: Ui.px(10)
                }
                Repeater {
                    model: qcol.modelData.options
                    delegate: Rectangle {
                        id: opt
                        required property var modelData
                        readonly property bool on: { card.picks; return card.picked(qcol.modelData, opt.modelData.label) }
                        Layout.fillWidth: true
                        implicitHeight: optCol.implicitHeight + 14
                        radius: Ui.r(9)
                        color: on ? Qt.rgba(Ui.accent.r, Ui.accent.g, Ui.accent.b, 0.22) : optHover.hovered ? Ui.cardHover : Ui.well
                        border.width: 1
                        border.color: on ? Ui.accent : Ui.line
                        scale: optTap.pressed ? 0.98 : 1
                        Behavior on scale { NumberAnimation { duration: 80 } }
                        Behavior on color { ColorAnimation { duration: 120 } }
                        HoverHandler { id: optHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { id: optTap; onTapped: card.pick(qcol.modelData, opt.modelData.label) }
                        // A ring for one choice, a square for several; filled when picked.
                        Rectangle {
                            id: marker
                            x: 10
                            anchors.verticalCenter: parent.verticalCenter
                            width: 16; height: 16
                            radius: qcol.modelData.multiSelect ? 4 : 8
                            color: opt.on ? Ui.accent : "transparent"
                            border.width: opt.on ? 0 : 1.5
                            border.color: Ui.faint
                            Icon { anchors.centerIn: parent; visible: opt.on; size: 12; stroke: 2.4; path: Ui.icons.check; tint: Ui.accentInk }
                        }
                        Column {
                            id: optCol
                            x: 36; y: 7
                            width: parent.width - 46
                            spacing: 2
                            Text { text: opt.modelData.label; color: Ui.text; font.pixelSize: Ui.body; width: parent.width; wrapMode: Text.Wrap }
                            Text {
                                visible: !!opt.modelData.description
                                text: opt.modelData.description || ""
                                color: Ui.dim; font.pixelSize: Ui.small; width: parent.width; wrapMode: Text.Wrap
                            }
                        }
                    }
                }
                // none of these: say it your way
                Field {
                    Layout.fillWidth: true
                    placeholder: qsTr("Other… say it in your own words")
                    onInputTextChanged: card.answerFreely(qcol.modelData, text)
                    onAccepted: if (card.complete) hub.answer(card.requestId, card.picks)
                }
            }
        }
        RowLayout {
            visible: card.kind === "question"
            Layout.fillWidth: true
            PillButton { text: qsTr("Answer in terminal"); textColor: Ui.dim; onClicked: hub.replyInTerminal(card.requestId) }
            Item { Layout.fillWidth: true }
            PillButton {
                text: qsTr("Send")
                primary: true
                tint: Ui.accent
                enabledLook: card.complete
                visible: card.questions.length > 1 || (card.questions.length === 1 && (card.questions[0].multiSelect || !!card.others[card.questions[0].question]))
                onClicked: hub.answer(card.requestId, card.picks)
            }
        }
    }
}
