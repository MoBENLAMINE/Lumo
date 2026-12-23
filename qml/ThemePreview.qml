import QtQuick
import QtQuick.Layouts

// A small island with made-up sessions, in the theme being tried in Settings →
// Themes: the same frame, pages, buttons and sliders as the real one. It lives
// in an engine of its own (src/LookPreview.cpp), so this Ui is not the app's.
Item {
    id: root
    property string spec
    property color accent: "#D97757"
    property string scene: "agents"
    property url picture
    property string clothes
    signal picked(string scene)

    readonly property bool fontIsland: true     // Looks::setFont leaves these texts alone
    readonly property string family: Ui.font

    clip: true

    Binding { target: Ui; property: "look"; value: JSON.parse(root.spec || "{}"); when: root.spec.length > 2 }
    Binding { target: Ui; property: "accent"; value: root.accent }
    Binding { target: Ui; property: "reduceMotion"; value: Ui.look.motion === "still" }

    readonly property var worn: clothes.split(",")
    readonly property bool pill: scene === "pill"
    // One animation anywhere redraws every window of Lumo, the island too: still
    // when nobody works in the settings.
    readonly property bool awake: visible && Window.active

    // ------------------------------------------------------------ the desktop behind
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: Ui.light ? "#CFE0EE" : "#24304A" }
            GradientStop { position: 0.55; color: Ui.light ? "#EAD9DD" : "#3A2B4A" }
            GradientStop { position: 1; color: Ui.light ? "#F3E3CF" : "#1A1626" }
        }
    }
    Image {
        anchors.fill: parent
        source: root.picture
        sourceSize: Qt.size(1200, 800)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }

    // ------------------------------------------------------------ the island
    Item {
        id: stage
        readonly property real wide: root.pill ? 380 : Ui.openWidth
        readonly property real k: Math.min(root.pill ? 1.5 : 1, (root.width - 28) / wide, (root.height - 18) / (island.height + Ui.lift + 6))
        width: wide
        height: island.height
        x: (root.width - wide * k) / 2
        transformOrigin: Item.TopLeft
        scale: k

        Item {
            id: island
            y: Ui.lift
            width: parent.width
            height: root.pill ? pills.height : Math.max(col.y + col.implicitHeight, sideNav.active ? sideNav.y + sideNav.height - 4 : 0) + 14 + Ui.inset.bottom + (bottomNav.active ? bottomNav.height + 10 : 0)

            IslandFrame {
                id: frame
                visible: !root.pill
                anchors.fill: parent
                open: true; live: root.awake
                rim: root.scene === "request" ? Ui.soft(Ui.warn, 0.55) : Ui.soft(Ui.lumo, 0.22)
                rimLit: root.scene === "request"
                lamp: Qt.point(col.x + 20, col.y + 20)
                head: topNav.active ? col.y + topNav.y + topNav.height + 6 : 60
                onTurned: (step) => root.turn(step)
            }

            Component {
                id: pageNav
                PageNav {
                    pages: root.pages
                    current: ({ agents: "agents", request: "agents", music: "media", controls: "controls", settings: "tools" })[root.scene] || ""
                    counts: ({ agents: 3 })
                    onPicked: (id) => root.picked(({ agents: "agents", media: "music", controls: "controls", tools: "settings" })[id] || root.scene)
                }
            }
            Loader { id: sideNav; active: Ui.navPlace === "side" && !root.pill; x: 8; y: col.y + 50; sourceComponent: pageNav }
            Loader {
                id: bottomNav
                active: Ui.navPlace === "bottom" && !root.pill
                x: col.x; y: parent.height - height - 10 - Ui.inset.bottom; width: col.width
                sourceComponent: pageNav
            }

            ColumnLayout {
                id: col
                visible: !root.pill
                readonly property real beside: sideNav.active ? 52 : 0
                width: Ui.openWidth - 32 - 2 * Ui.inset.side - beside
                x: (parent.width - width + beside) / 2
                y: 12 + Ui.inset.top
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Mascot {
                        size: 40; color: Ui.lumo; alive: root.awake
                        mood: root.scene === "request" ? "alert" : root.scene === "agents" ? "working" : root.scene === "music" ? "happy" : "idle"
                        head: root.worn[0] || ""; outfit: root.worn[1] || ""
                        badge: root.scene === "request"
                    }
                    ColumnLayout {
                        spacing: 0
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: root.scene === "request" ? qsTr("Lumo needs you") : root.scene === "agents" ? qsTr("2 agents working") : qsTr("All quiet")
                            color: root.scene === "request" ? Ui.warn : Ui.text
                            font.pixelSize: Ui.title; font.family: Ui.headFont; font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                        Text { Layout.fillWidth: true; text: qsTr("Rewriting the login page"); color: Ui.dim; font.pixelSize: Ui.small; elide: Text.ElideRight }
                    }
                    UsageRing { size: 28; label: "5h"; percent: 42; Layout.bottomMargin: 8 }
                    IconButton { icon: Ui.icons.mic }
                    IconButton { icon: Ui.icons.gear; onClicked: root.picked("settings") }
                }
                Loader { id: topNav; active: Ui.navPlace === "top"; visible: active; Layout.fillWidth: true; sourceComponent: pageNav }
                Loader {
                    Layout.fillWidth: true
                    sourceComponent: ({ agents: agentsScene, request: requestScene, music: musicScene, controls: controlsScene, settings: settingsScene })[root.scene] || agentsScene
                }
            }

            // ---- the resting pill, in three moments
            Column {
                id: pills
                visible: root.pill
                width: parent.width
                spacing: 26
                Repeater {
                    model: root.pill ? [{ w: 190, mood: "idle", text: "14:32", more: "" }, { w: 330, mood: "working", text: qsTr("Rewriting the login page"), more: "42%" }, { w: 350, mood: "happy", text: qsTr("Checks passed"), more: "#22" }] : []
                    Item {
                        id: one
                        required property var modelData
                        required property int index
                        width: modelData.w; height: Ui.compactHeight
                        x: (pills.width - width) / 2
                        IslandFrame {
                            anchors.fill: parent
                            open: false; live: root.awake
                            rimLit: one.modelData.mood === "happy"
                            rim: one.modelData.mood === "happy" ? Ui.soft(Ui.good, 0.55) : Ui.soft(Ui.lumo, 0.22)
                            lamp: Qt.point(28, height / 2)
                        }
                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            x: 14; spacing: 10
                            Mascot { size: 26; color: Ui.lumo; mood: one.modelData.mood; alive: false; head: root.worn[0] || ""; outfit: root.worn[1] || "" }
                            Text { anchors.verticalCenter: parent.verticalCenter; text: one.modelData.text; color: Ui.text; font.pixelSize: Ui.body; font.weight: Font.Medium; font.family: Ui.headFont }
                        }
                        Text { anchors.verticalCenter: parent.verticalCenter; anchors.right: parent.right; anchors.rightMargin: 16; text: one.modelData.more; color: one.modelData.mood === "happy" ? Ui.good : Ui.dim; font.pixelSize: Ui.small }
                    }
                }
            }
        }
    }

    readonly property var pages: [
        { id: "agents", icon: Ui.icons.agents, label: qsTr("Agents") }, { id: "chat", icon: Ui.icons.chat, label: qsTr("Chat") },
        { id: "media", icon: Ui.icons.music, label: qsTr("Media") }, { id: "today", icon: Ui.icons.today, label: qsTr("Today") },
        { id: "controls", icon: Ui.icons.sliders, label: qsTr("Controls") }, { id: "tools", icon: Ui.icons.tools, label: qsTr("Tools") }
    ]
    function turn(step) {
        const all = ["agents", "music", "controls", "settings"], at = Math.max(0, all.indexOf(scene))
        picked(all[(at + step + all.length) % all.length])
    }

    component Card: Rectangle {
        id: card
        property string status: "idle"
        default property alias content: inside.data
        width: parent ? parent.width : 0
        implicitHeight: inside.implicitHeight + 24
        radius: Ui.r(14)
        color: Ui.tone(status)
        border.width: Math.max(1, Ui.edgeWidth)
        border.color: status === "waiting" ? Ui.soft(Ui.warn, 0.5) : Ui.edge
        ColumnLayout { id: inside; x: 14; y: 12; width: parent.width - 28; spacing: 8 }
    }
    component Session: Card {
        id: session
        property string project
        property string doing
        property string state_
        property string added
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Mascot { size: 24; color: Ui.lumo; alive: false; mood: session.status === "working" ? "working" : session.status === "waiting" ? "alert" : "idle" }
            Text { Layout.fillWidth: true; text: session.project; color: Ui.text; font.pixelSize: Ui.body; font.weight: Font.DemiBold; elide: Text.ElideRight }
            Text { visible: session.added.length > 0; text: "+" + session.added; color: Ui.readableOn(Ui.good, Ui.tone(session.status)); font.pixelSize: Ui.small; font.family: Ui.mono }
            Rectangle {
                implicitWidth: tag.implicitWidth + 16; implicitHeight: 20; radius: Ui.r(10)
                color: Ui.soft(Ui.statusColor(session.status), 0.16)
                Text { id: tag; anchors.centerIn: parent; text: session.state_; color: Ui.statusColor(session.status); font.pixelSize: Ui.px(10); font.weight: Font.DemiBold }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Rectangle { implicitWidth: 7; implicitHeight: 7; radius: 3.5; color: Ui.statusColor(session.status) }
            Text { Layout.fillWidth: true; text: session.doing; color: session.status === "working" ? Ui.text : Ui.dim; font.pixelSize: Ui.body; elide: Text.ElideRight }
        }
    }

    Component {
        id: agentsScene
        Column {
            spacing: Ui.gap
            Session { status: "working"; project: qsTr("Online shop"); doing: qsTr("Rewriting the login page"); state_: qsTr("Working"); added: "128" }
            Session { status: "waiting"; project: qsTr("Mobile app"); doing: qsTr("Wants to run the tests"); state_: qsTr("Needs you") }
            Session { status: "done"; project: qsTr("Portfolio"); doing: qsTr("Finished"); state_: qsTr("Done"); added: "42" }
        }
    }
    Component {
        id: requestScene
        Column {
            spacing: Ui.gap
            Card {
                status: "waiting"
                RowLayout {
                    spacing: 8
                    Icon { path: Ui.icons.terminal; size: 16; tint: Ui.warn }
                    Text { Layout.fillWidth: true; text: qsTr("Run a command?"); color: Ui.text; font.pixelSize: Ui.title; font.family: Ui.headFont; font.weight: Font.DemiBold; elide: Text.ElideRight }
                    Text { text: qsTr("Mobile app"); color: Ui.dim; font.pixelSize: Ui.small }
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 38; radius: Ui.r(8); color: Ui.well
                    border.width: Ui.edgeWidth; border.color: Ui.edge
                    Text { x: 12; width: parent.width - 24; anchors.verticalCenter: parent.verticalCenter; text: "npm run test -- --watch=false"; color: Ui.text; font.pixelSize: Ui.small + 1; font.family: Ui.mono; elide: Text.ElideRight }
                }
                Row {
                    spacing: 8
                    PillButton { text: qsTr("Allow"); primary: true; tint: Ui.accent }
                    PillButton { text: qsTr("Always") }
                    PillButton { text: qsTr("Deny"); textColor: Ui.bad }
                }
            }
            Session { status: "working"; project: qsTr("Online shop"); doing: qsTr("Rewriting the login page"); state_: qsTr("Working"); added: "128" }
        }
    }
    Component {
        id: musicScene
        Card {
            RowLayout {
                Layout.fillWidth: true
                spacing: 14
                Rectangle {
                    implicitWidth: 84; implicitHeight: 84; radius: Ui.r(12)
                    gradient: Gradient { GradientStop { position: 0; color: Ui.accent } GradientStop { position: 1; color: Ui.mix(Ui.accent, Ui.info, 0.7) } }
                    Icon { anchors.centerIn: parent; path: Ui.icons.music; size: 30; tint: Ui.accentInk }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Text { Layout.fillWidth: true; text: qsTr("Night drive"); color: Ui.text; font.pixelSize: Ui.px(18); font.family: Ui.headFont; font.weight: Font.Bold; elide: Text.ElideRight }
                    Text { text: qsTr("The Lanterns"); color: Ui.dim; font.pixelSize: Ui.body }
                    Row {
                        Layout.topMargin: 4
                        spacing: 8
                        IconButton { icon: Ui.icons.skipBack }
                        IconButton { icon: Ui.icons.pause; active: true; activeTint: Ui.accent }
                        IconButton { icon: Ui.icons.skipForward }
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 4; radius: 2; color: Ui.track
                Rectangle { width: parent.width * 0.38; height: 4; radius: 2; color: Ui.accent }
            }
            RowLayout {
                Text { Layout.fillWidth: true; text: "1:24"; color: Ui.faint; font.pixelSize: Ui.small; font.family: Ui.mono }
                Text { text: "3:41"; color: Ui.faint; font.pixelSize: Ui.small; font.family: Ui.mono }
            }
            Level { Layout.fillWidth: true; icon: Ui.icons.volume; value: 60 }
        }
    }
    Component {
        id: controlsScene
        ColumnLayout {
            id: controls
            property real volume: 60
            property real light: 80
            property var on: [true, false, true]
            spacing: Ui.gap
            RowLayout {
                Layout.fillWidth: true
                spacing: Ui.gap
                Repeater {
                    model: [{ icon: Ui.icons.wifi, label: qsTr("Wi-Fi"), detail: qsTr("Home") }, { icon: Ui.icons.bluetooth, label: qsTr("Bluetooth"), detail: qsTr("Off") }, { icon: Ui.icons.moon, label: qsTr("Focus"), detail: qsTr("On") }]
                    Tile {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        icon: modelData.icon; label: modelData.label; detail: modelData.detail; on: controls.on[index]
                        onToggled: { const a = controls.on.slice(); a[index] = !a[index]; controls.on = a }
                    }
                }
            }
            Card {
                Layout.fillWidth: true
                Level { Layout.fillWidth: true; icon: Ui.icons.volume; value: controls.volume; onMoved: (v) => controls.volume = v }
                Level { Layout.fillWidth: true; icon: Ui.icons.sun; value: controls.light; onMoved: (v) => controls.light = v }
            }
        }
    }
    Component {
        id: settingsScene
        ColumnLayout {
            id: rows
            property var on: [true, false, true]
            spacing: Ui.gap
            SetGroup {
                title: qsTr("Settings")
                Repeater {
                    model: [[qsTr("Sounds"), qsTr("A chime when Claude finishes.")], [qsTr("Always show"), qsTr("The pill stays when nothing happens.")], [qsTr("Dance"), qsTr("Lumo moves to the music.")]]
                    SetRow {
                        required property var modelData
                        required property int index
                        title: modelData[0]; description: modelData[1]
                        Toggle { on: rows.on[index]; onToggled: (v) => { const a = rows.on.slice(); a[index] = v; rows.on = a } }
                    }
                }
            }
        }
    }
}
