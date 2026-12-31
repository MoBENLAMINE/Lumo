import QtQuick
import QtQuick.Layouts

// What your agents did, today or over the week, and where your plan is heading.
Rectangle {
    id: card
    property int days: 1
    property bool live: false
    readonly property var data_: { stats.revision; return live ? stats.recap(days) : ({ prompts: 0, tools: 0, edits: 0, added: 0, removed: 0, minutes: 0, done: 0, projects: [], days: [] }) }
    function time(min) { return min < 60 ? qsTr("%1 min").arg(min) : qsTr("%1 h %2").arg(Math.floor(min / 60)).arg(String(min % 60).padStart(2, "0")) }
    function clock(ms) { return new Date(ms).toLocaleString(Qt.locale(shell.language === "ar" ? "ar_MA" : (shell.language || Qt.locale().name)), new Date(ms).toDateString() === new Date().toDateString() ? Ui.timeFormat() : "ddd " + Ui.timeFormat()) }

    // The card as a picture, on the shelf (and in Pictures/Nilo), to share.
    function share() {
        picture.grabToImage((shot) => {
            const file = tools.pictureFile("nilo-recap")
            if (shot.saveToFile(file)) { tools.addToShelf([(shell.windows ? "file:///" : "file://") + file], ""); shared.restart() }
        }, Qt.size(picture.width * 2, picture.height * 2))
    }
    Timer { id: shared; interval: 4000 }

    implicitHeight: col.implicitHeight + 24
    radius: Ui.r(14)
    border.width: Ui.edgeWidth
    border.color: Ui.edge
    color: Ui.card
    ColumnLayout {
        id: col
        x: 12; y: 12
        width: parent.width - 24
        spacing: 10
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            PillButton { text: qsTr("Today"); implicitHeight: 24; checked: card.days === 1; tint: Ui.accent; onClicked: card.days = 1 }
            PillButton { text: qsTr("This week"); implicitHeight: 24; checked: card.days === 7; tint: Ui.accent; onClicked: card.days = 7 }
            Item { Layout.fillWidth: true }
            PillButton { implicitHeight: 24; text: shared.running ? qsTr("On the shelf (Tools)") : qsTr("Make a picture"); textColor: shared.running ? Ui.good : Ui.info; onClicked: card.share() }
        }
        Rectangle {
            id: picture
            Layout.fillWidth: true
            implicitHeight: inner.implicitHeight + 20
            radius: Ui.r(12)
            border.width: Ui.edgeWidth
            border.color: Ui.edge
            color: Ui.card
            ColumnLayout {
                id: inner
                x: 10; y: 10
                width: parent.width - 20
                spacing: 12
                RowLayout {
                    spacing: 10
                    Mascot { size: 30; alive: false; mood: "happy"; head: Ui.headFor(shell.head, false); outfit: Ui.outfitChoice(shell.outfit) }
                    Text { text: card.days === 1 ? qsTr("My day with Claude") : qsTr("My week with Claude"); color: Ui.text; font.pixelSize: Ui.title; font.family: Ui.headFont; font.weight: Font.DemiBold }
                }
                GridLayout {
                    Layout.fillWidth: true
                    columns: 4
                    component Number_: Column {
                        property string value
                        property string label
                        Layout.fillWidth: true
                        Layout.preferredWidth: 100
                        Text { text: parent.value; color: Ui.text; font.pixelSize: Ui.px(20); font.weight: Font.DemiBold }
                        Text { text: parent.label; color: Ui.dim; font.pixelSize: Ui.small }
                    }
                    Number_ { value: card.time(card.data_.minutes); label: qsTr("of work") }
                    Number_ { value: card.data_.prompts; label: qsTr("requests") }
                    Number_ { value: card.data_.done; label: qsTr("finished") }
                    Number_ { value: "+" + card.data_.added + " −" + card.data_.removed; label: qsTr("lines") }
                }
                // the week, day by day
                Row {
                    id: bars
                    visible: card.days > 1
                    Layout.fillWidth: true
                    spacing: 8
                    readonly property int most: Math.max(1, ...card.data_.days.map(d => d.minutes))
                    Repeater {
                        model: card.data_.days
                        Column {
                            required property var modelData
                            // from the card, not the row: a row as wide as its columns would never settle
                            width: (card.width - 92) / 7
                            spacing: 4
                            Item {
                                width: parent.width; height: 46
                                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: Math.max(2, 46 * modelData.minutes / bars.most); radius: 3; color: modelData.minutes ? Ui.accent : Ui.line }
                            }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.day; color: Ui.faint; font.pixelSize: Ui.px(10) }
                        }
                    }
                }
                Repeater {
                    model: card.data_.projects.slice(0, 4)
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text { Layout.fillWidth: true; text: modelData.name; color: Ui.text; font.pixelSize: Ui.body; elide: Text.ElideRight }
                        Text { text: card.time(modelData.minutes); color: Ui.dim; font.pixelSize: Ui.small }
                    }
                }
            }
        }
        // at this pace
        Text {
            visible: hub.hasUsage
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: hub.fiveHourRunsOut || hub.sevenDayRunsOut ? Ui.warn : Ui.dim
            font.pixelSize: Ui.small
            text: hub.fiveHourRunsOut ? qsTr("At this pace, your 5-hour limit runs out at %1.").arg(card.clock(hub.fiveHourRunsOut))
                : hub.sevenDayRunsOut ? qsTr("At this pace, your weekly limit runs out %1.").arg(card.clock(hub.sevenDayRunsOut))
                : qsTr("At this pace, your plan lasts until it resets.")
        }
    }
}
