import QtQuick

// One page in Settings' sidebar, in the theme's own way: the same nine as the
// island's PageNav, stood upright. `ink`, `dim` and `card` are the sidebar's.
Item {
    id: nav
    property string title
    property string icon
    property int index: 0
    property int count: 1
    property int at: 0                  // the current page's place in the list
    property color ground: Ui.ground    // what the sidebar is made of
    property color ink: Ui.text
    property color dim: Ui.dim
    property color card: Ui.card
    signal picked()

    readonly property string kind: Ui.look.nav
    readonly property bool current: at === index
    readonly property color mark: Ui.readableOn(Ui.accent, ground)
    // how far the orbit carries this planet to the right
    readonly property real bend: { const t = count > 1 ? index / (count - 1) * 2 - 1 : 0; return 16 * (1 - t * t) }
    // where the icon and the name start: anchored, so they swap sides with the layout
    readonly property real iconX: kind === "line" ? 3 : kind === "orbit" ? 2 + bend : 9
    readonly property real labelX: kind === "words" ? 18 : kind === "line" ? 40 : kind === "orbit" ? 38 + bend : 45

    implicitHeight: 38
    activeFocusOnTab: true
    Accessible.role: Accessible.PageTab
    Accessible.name: title
    Accessible.selected: current
    Accessible.onPressAction: picked()
    Keys.onPressed: (e) => { if (e.key === Qt.Key_Space || e.key === Qt.Key_Return || e.key === Qt.Key_Enter) { e.accepted = true; picked() } }

    // the metro line, travelled up to the current page
    Rectangle {
        visible: nav.kind === "line"
        x: 14; width: 4
        y: nav.index === 0 ? parent.height / 2 : -2
        height: (nav.index === 0 || nav.index === nav.count - 1 ? parent.height / 2 : parent.height) + 2
        color: nav.index < nav.at ? nav.mark : Ui.mix(nav.ground, nav.ink, 0.3)
    }
    Rectangle {
        visible: nav.kind === "line" && nav.current && nav.index > 0
        x: 14; y: -2; width: 4; height: parent.height / 2 + 2
        color: nav.mark
    }
    // a key's side, seen until it's pressed
    Rectangle {
        visible: nav.kind === "keys" && !nav.current
        x: plate.x; y: plate.y + 3; width: plate.width; height: plate.height; radius: plate.radius
        color: Ui.mix(Ui.line, "#000000", 0.35)
    }

    Rectangle {
        id: plate
        visible: nav.kind !== "words" && nav.kind !== "line" && nav.kind !== "orbit"
        y: nav.kind === "keys" ? (nav.current ? 4 : 1) : nav.kind === "stars" ? 1 : 0
        width: parent.width
        height: nav.kind === "keys" ? parent.height - 6 : nav.kind === "stars" ? parent.height - 2 : parent.height
        radius: nav.kind === "tabs" ? 0 : nav.kind === "rail" || nav.kind === "dock" ? Ui.rc(height) : nav.kind === "keys" ? Ui.r(8) : Ui.r(9)
        color: nav.kind === "keys" ? (nav.current ? Ui.accent : hover.hovered ? Ui.controlHover : Ui.control)
             : nav.kind === "tabs" ? (nav.current ? nav.ink : hover.hovered ? nav.card : "transparent")
             : nav.kind === "stars" ? (nav.current ? Ui.shell : hover.hovered ? nav.card : "transparent")
             : nav.kind === "side" ? (nav.current ? Ui.control : hover.hovered ? nav.card : "transparent")
             : nav.current ? Ui.soft(Ui.accent, nav.kind === "dock" ? 0.2 : 0.16) : hover.hovered ? nav.card : "transparent"
        Behavior on color { ColorAnimation { duration: 120 } }
        Rectangle {
            visible: nav.current && nav.kind === "side"
            width: 3; height: 18; radius: 1.5
            anchors.verticalCenter: parent.verticalCenter
            color: Ui.accent
        }
    }
    // the lamp behind the current word
    Rectangle {
        visible: nav.kind === "words" && (nav.current || hover.hovered)
        x: 4; y: 4; width: 3; height: parent.height - 8; radius: 1.5
        color: Ui.accent
        opacity: nav.current ? 1 : 0.35
    }

    // what holds the icon
    Item {
        id: seat
        width: 26; height: 26
        anchors.left: parent.left
        anchors.leftMargin: nav.iconX
        anchors.verticalCenter: plate.verticalCenter
        Repeater {   // an eight-pointed star
            model: nav.kind === "stars" ? 2 : 0
            Rectangle {
                required property int index
                anchors.centerIn: parent
                width: 19; height: 19; rotation: index * 45; antialiasing: true
                color: nav.current ? Ui.shellInk : nav.card
            }
        }
        Rectangle {   // a station
            visible: nav.kind === "line"
            readonly property real d: nav.current ? 22 : 14
            anchors.centerIn: parent
            width: d; height: d; radius: d / 2
            color: nav.current ? nav.ink : nav.ground
            border.width: nav.current ? 5 : 3
            border.color: nav.index <= nav.at ? nav.mark : Ui.mix(nav.ground, nav.ink, 0.45)
        }
        Rectangle {   // the current planet's light
            visible: nav.kind === "orbit" && nav.current
            anchors.centerIn: parent
            width: 40; height: 40; radius: 20
            color: Ui.soft(Ui.accent, 0.2)
        }
        Rectangle {   // a planet
            visible: nav.kind === "orbit"
            anchors.centerIn: parent
            width: nav.current ? 30 : 26; height: width; radius: width / 2
            color: nav.current ? Ui.accent : hover.hovered ? Ui.controlHover : Ui.panel
        }
        Icon {
            visible: nav.kind !== "line" && nav.kind !== "words"
            anchors.centerIn: parent
            path: nav.icon
            size: nav.kind === "stars" || nav.kind === "orbit" ? 14 : 18
            tint: nav.kind === "stars" ? (nav.current ? Ui.readableOn(Ui.shell, Ui.shellInk) : nav.dim)
                : nav.kind === "orbit" ? (nav.current ? Ui.accentInk : nav.dim)
                : nav.kind === "keys" ? (nav.current ? Ui.accentInk : Ui.dim)
                : nav.kind === "tabs" ? (nav.current ? nav.ground : nav.dim)
                : nav.current ? nav.mark : nav.dim
        }
    }
    Text {
        anchors.left: parent.left
        anchors.leftMargin: nav.labelX
        width: parent.width - nav.labelX - 6
        anchors.verticalCenter: plate.verticalCenter
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignLeft   // mirrored with the layout: the leading edge, whatever the first letter
        text: nav.title
        font.family: nav.kind === "words" || nav.kind === "tabs" ? Ui.headFont : Ui.font
        font.pixelSize: nav.kind === "words" ? Ui.px(17) : nav.kind === "tabs" ? Ui.px(19) : Ui.body + 1
        font.weight: nav.current && nav.kind !== "tabs" ? Font.DemiBold : Font.Normal
        color: nav.kind === "keys" ? (nav.current ? Ui.accentInk : Ui.text)
             : nav.kind === "tabs" && nav.current ? nav.ground
             : nav.kind === "stars" && nav.current ? Ui.shellInk
             : nav.current || hover.hovered ? nav.ink : nav.dim
    }
    Rectangle {   // the keyboard is here
        visible: nav.activeFocus
        anchors.fill: parent
        radius: Ui.r(9)
        color: "transparent"
        border.width: 2
        border.color: nav.mark
    }
    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: nav.picked() }
}
