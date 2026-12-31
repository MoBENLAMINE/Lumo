import QtQuick

// The island's pages, as the theme shows them: a rail of icons that opens on
// the current name, plain words, stars, folder tabs, a column on the side, a
// dock, a metro line, a synth's keys or planets on their orbit.
Item {
    id: nav
    property var pages: []          // [{ id, icon, label }]
    property string current
    property var counts: ({})       // id → how many
    signal picked(string id)

    readonly property string kind: Ui.look.nav
    readonly property bool side: kind === "side"
    readonly property int at: pages.findIndex(p => p.id === current)
    readonly property real slot: width / Math.max(1, pages.length)
    implicitWidth: side ? 44 : 400
    implicitHeight: side ? pages.length * 42 : ({ rail: 34, words: 30, stars: 46, tabs: 34, dock: 50, line: 52, keys: 50, orbit: 62 })[kind] || 34

    function step(n) {
        if (!pages.length) return
        picked(pages[Math.max(0, Math.min(pages.length - 1, at + n))].id)
    }
    function count(id) { return counts[id] || 0 }
    // Arabic reads right to left: the first page sits on the right
    function slotOf(i) { return Ui.rtl ? pages.length - 1 - i : i }

    // ------------------------------------------------------------ what lies behind
    Rectangle {
        visible: nav.kind === "rail"
        anchors.fill: parent
        radius: Ui.rc(34)
        color: Ui.card
        border.width: Ui.edgeWidth
        border.color: Ui.edge
    }
    Rectangle {   // the dock's bar, the line's sign
        visible: nav.kind === "dock" || nav.kind === "line"
        anchors.fill: parent
        radius: Ui.r(nav.kind === "dock" ? 16 : 10)
        color: nav.kind === "line" ? Ui.shell : Ui.card
        border.width: nav.kind === "dock" ? Ui.edgeWidth : 0
        border.color: Ui.edge
        Rectangle {
            visible: nav.kind === "line"
            x: nav.slot / 2; y: 15
            width: parent.width - nav.slot; height: 4
            color: Ui.mix(Ui.shell, Ui.shellInk, 0.35)
            Rectangle { width: Math.max(0, nav.at) * nav.slot; height: 4; color: Ui.readableOn(Ui.accent, Ui.shell); Behavior on width { enabled: !Ui.reduceMotion; NumberAnimation { duration: 260; easing.type: Easing.OutCubic } } }
        }
    }
    Canvas {   // the orbit
        id: arc
        visible: nav.kind === "orbit"
        anchors.fill: parent
        readonly property color ink: Ui.alpha(Ui.text, 0.28)
        onInkChanged: requestPaint()
        onVisibleChanged: requestPaint()
        onWidthChanged: requestPaint()
        onPaint: {
            const c = getContext("2d")
            c.reset()
            c.strokeStyle = ink; c.setLineDash([3, 5]); c.beginPath()
            for (let i = 0; i <= 60; i++) { const x = nav.slot / 2 + (width - nav.slot) * i / 60; i ? c.lineTo(x, nav.dip(x)) : c.moveTo(x, nav.dip(x)) }
            c.stroke()
        }
    }
    // how low the orbit hangs at x
    function dip(x) { const t = (x - width / 2) / (width / 2); return 40 - t * t * 24 }

    // ------------------------------------------------------------ the pages
    // rail: the one you're on is wide enough for its name; the others share the rest
    readonly property real wide: Math.min(width * 0.36, name.implicitWidth + 58)
    Text { id: name; visible: false; font.pixelSize: Ui.body; font.weight: Font.DemiBold; text: nav.at >= 0 ? nav.pages[nav.at].label : "" }

    Repeater {
        model: nav.pages
        Item {
            id: page
            required property var modelData
            required property int index
            readonly property bool on: nav.current === modelData.id
            readonly property int n: nav.count(modelData.id)
            readonly property bool labelled: ["words", "dock", "line", "keys"].indexOf(nav.kind) >= 0 || (nav.kind === "rail" && on)
            readonly property real thin: (nav.width - 6 - nav.wide) / Math.max(1, nav.pages.length - (nav.at >= 0 ? 1 : 0))

            Accessible.role: Accessible.PageTab
            Accessible.name: modelData.label
            Accessible.selected: on
            Accessible.onPressAction: nav.picked(modelData.id)

            x: nav.side ? 0 : nav.kind === "rail" ? 3 + nav.slotOf(index) * thin + (nav.at >= 0 && nav.slotOf(index) > nav.slotOf(nav.at) ? nav.wide - thin : 0) : nav.slotOf(index) * nav.slot
            y: nav.side ? index * 42 : nav.kind === "rail" ? 3 : 0
            width: nav.side ? nav.width : nav.kind === "rail" ? (on ? nav.wide : thin) : nav.slot
            height: nav.side ? 42 : nav.kind === "rail" ? 28 : nav.height
            Behavior on width { enabled: !Ui.reduceMotion && nav.kind === "rail"; NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
            Behavior on x { enabled: !Ui.reduceMotion && nav.kind === "rail"; NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }

            // a key's side, seen until it's pressed
            Rectangle { visible: nav.kind === "keys" && !page.on; x: plate.x; y: 3; width: plate.w; height: plate.h; radius: plate.radius; color: Ui.mix(Ui.line, "#000000", 0.35) }
            // the current planet's light
            Rectangle { visible: nav.kind === "orbit" && page.on; x: plate.x - 8; y: plate.y - 8; width: plate.w + 16; height: width; radius: width / 2; color: Ui.alpha(Ui.accent, 0.18) }
            // what holds the icon or the name
            Rectangle {
                id: plate
                visible: ["rail", "tabs", "side", "dock", "keys", "orbit"].indexOf(nav.kind) >= 0
                readonly property real w: nav.kind === "rail" ? page.width : nav.kind === "tabs" ? page.width - 4 : nav.kind === "keys" ? page.width - 5 : nav.kind === "dock" ? 46 : nav.kind === "orbit" ? (page.on ? 38 : 28) : 38
                readonly property real h: nav.kind === "rail" ? 28 : nav.kind === "tabs" ? page.height : nav.kind === "keys" ? page.height - 3 : nav.kind === "dock" ? 26 : nav.kind === "orbit" ? w : 36
                width: w; height: h
                x: (page.width - w) / 2
                y: nav.kind === "dock" ? 5 : nav.kind === "orbit" ? nav.dip(page.x + page.width / 2) - h / 2 : nav.kind === "side" ? 3 : nav.kind === "keys" ? (page.on ? 3 : 0) : 0
                radius: nav.kind === "orbit" ? w / 2 : nav.kind === "tabs" ? Ui.r(8) : Ui.rc(nav.kind === "keys" ? 24 : h)
                color: nav.kind === "orbit" ? (page.on ? Ui.accent : hover.hovered ? Ui.controlHover : Ui.control)
                     : nav.kind === "keys" ? (page.on ? Ui.accent : hover.hovered ? Ui.controlHover : Ui.control)
                     : nav.kind === "tabs" ? (page.on ? Ui.text : hover.hovered ? Ui.controlHover : "transparent")
                     : nav.kind === "dock" ? (page.on ? Ui.soft(Ui.accent, 0.2) : hover.hovered ? Ui.control : "transparent")
                     : nav.kind === "side" ? (page.on ? Ui.control : hover.hovered ? Ui.card : "transparent")
                     : page.on ? Ui.line : hover.hovered ? Ui.cardHover : "transparent"
                border.width: nav.kind === "keys" || nav.kind === "orbit" ? 1 : nav.kind === "tabs" && !page.on ? Math.max(1, Ui.edgeWidth) : 0
                border.color: nav.kind === "orbit" && page.on ? Ui.accent : Ui.line
                Behavior on color { ColorAnimation { duration: 120 } }
                Rectangle { visible: nav.kind === "side" && page.on; x: 0; anchors.verticalCenter: parent.verticalCenter; width: 3; height: 18; radius: 1.5; color: Ui.accent }
            }
            // an eight-pointed star
            Item {
                visible: nav.kind === "stars"
                x: (page.width - width) / 2; y: 6; width: 34; height: 34
                Repeater {
                    model: nav.kind === "stars" ? 2 : 0
                    Rectangle {
                        required property int index
                        anchors.centerIn: parent
                        width: 25; height: 25; rotation: index * 45; antialiasing: true
                        color: page.on ? Ui.accent : hover.hovered ? Ui.controlHover : Ui.panel
                    }
                }
            }
            // a station
            Rectangle {
                visible: nav.kind === "line"
                readonly property real d: page.on ? 24 : 16
                x: (page.width - d) / 2; y: 17 - d / 2; width: d; height: d; radius: d / 2
                color: page.on ? Ui.shellInk : Ui.shell
                border.width: page.on ? 4 : 3
                border.color: page.index <= nav.at ? Ui.readableOn(Ui.accent, Ui.shell) : Ui.mix(Ui.shell, Ui.shellInk, 0.45)
                Behavior on width { enabled: !Ui.reduceMotion; NumberAnimation { duration: 160 } }
            }

            readonly property color ink: nav.kind === "orbit" || nav.kind === "keys" || nav.kind === "stars" ? (on ? Ui.accentInk : Ui.dim)
                                       : nav.kind === "tabs" ? (on ? Ui.ground : Ui.dim)
                                       : nav.kind === "line" ? Ui.shellInk
                                       : nav.kind === "words" ? (on ? Ui.accent : hover.hovered ? Ui.text : Ui.dim)
                                       : on || hover.hovered ? Ui.text : Ui.dim
            Icon {
                visible: nav.kind !== "words" && nav.kind !== "line"
                path: page.modelData.icon
                size: nav.kind === "orbit" ? (page.on ? 19 : 15) : nav.kind === "side" ? 18 : 16
                tint: page.ink
                x: nav.kind === "rail" && page.on ? (page.width - 22 - label.width - (badge.visible ? badge.width + 6 : 0)) / 2 : plate.x + (plate.w - size) / 2 + (nav.kind === "stars" ? 0 : 0)
                y: nav.kind === "stars" ? 23 - size / 2 : nav.kind === "keys" ? plate.y + 8 : plate.y + (plate.h - size) / 2
            }
            Text {
                id: label
                visible: page.labelled
                text: page.modelData.label
                color: page.ink
                opacity: nav.kind === "line" && !page.on ? 0.75 : 1
                font.pixelSize: nav.kind === "rail" || nav.kind === "words" ? Ui.body : Ui.px(10)
                font.weight: page.on ? Font.DemiBold : Font.Medium
                width: Math.min(implicitWidth, nav.kind === "rail" ? nav.wide - 58 + 22 : page.width - 4)
                elide: Text.ElideRight
                x: nav.kind === "rail" ? (page.width - 22 - width - (badge.visible ? badge.width + 6 : 0)) / 2 + 22 : (page.width - width) / 2
                y: nav.kind === "rail" || nav.kind === "words" ? (page.height - height) / 2 : nav.kind === "keys" ? plate.y + 27 : nav.kind === "line" ? 32 : 33
            }
            Rectangle {
                id: badge
                visible: page.n > 0 && page.modelData.id === "agents" && nav.kind !== "words"
                width: Math.max(16, number.implicitWidth + 8); height: 15; radius: 7.5
                x: nav.kind === "rail" ? (page.on ? label.x + label.width + 6 : page.width / 2 + 5) : page.width / 2 + (nav.kind === "stars" ? 8 : 7)
                y: nav.kind === "rail" ? (page.on ? 6.5 : 0) : nav.kind === "orbit" ? plate.y - 4 : 1
                color: page.on && nav.kind === "rail" ? Ui.soft(Ui.accent, 0.25) : Ui.panel
                border.width: nav.kind === "rail" ? 0 : 1
                border.color: Ui.line
                Text { id: number; anchors.centerIn: parent; text: page.n; color: page.on && nav.kind === "rail" ? Ui.accent : Ui.text; font.pixelSize: 10; font.weight: Font.DemiBold }
            }

            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: nav.picked(page.modelData.id) }
            // the name, for the pages showing only an icon
            Tip { target: page; shown: hover.hovered && !page.labelled; above: true; fontSize: Ui.small; text: page.modelData.label }
        }
    }
    // the wheel moves a page at a time
    WheelHandler { onWheel: (e) => nav.step(e.angleDelta.y < 0 || e.angleDelta.x < 0 ? 1 : -1) }
}
