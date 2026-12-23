import QtQuick
import QtQuick.Shapes

// The island's own shape, as the theme draws it: a notch hanging from the
// screen's edge, a panel floating under it, a mosaic with cut corners, or a
// handheld console with its screen and its buttons. Size it like the visible
// part of the island (for a panel, without the gap above it).
Item {
    id: frame
    property bool open: false
    property bool live: false          // may move: the island is open and seen
    property bool shown: true
    property color rim: Ui.line        // the island's edge, which says what goes on
    property bool rimLit: false        // and must be seen, even in a theme without an edge
    property alias lamp: pattern.lamp
    property alias head: pattern.head
    readonly property string kind: Ui.look.frame
    // the same corner for what follows the shape: the glass, the ripple
    readonly property real radius: open ? Ui.openRadius : Ui.pillRadius
    readonly property real cut: kind === "mosaic" ? (open ? 18 : 9) : 0
    readonly property bool consoleOpen: kind === "console" && open
    readonly property real edge: Math.max(Ui.look.border, rimLit ? 1 : 0)

    // the console's buttons
    signal turned(int step)      // left or right of the pad
    signal scrolled(int step)    // up or down
    signal pressedA()
    signal pressedB()
    signal selectPressed()
    signal startPressed()

    // ------------------------------------------------------------ notch and panel
    Rectangle {
        id: body
        visible: frame.kind === "notch" || frame.kind === "panel" || (frame.kind === "console" && !frame.open)
        readonly property real over: frame.kind === "panel" ? 0 : radius   // the top corners sit above the screen's edge
        y: -over
        width: parent.width
        height: parent.height + over
        radius: frame.radius
        antialiasing: true
        gradient: Gradient {
            GradientStop { position: 0; color: Ui.island }
            GradientStop { position: 1; color: Ui.islandLow }
        }
        Behavior on radius { enabled: !Ui.reduceMotion; NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
        border.width: frame.edge
        border.color: frame.rimLit || Ui.look.border === 1 && frame.kind === "notch" ? frame.rim : Ui.line
        Behavior on border.color { ColorAnimation { duration: 300 } }

        // Glass: a sheen that falls off down the shape, a bright lip along the
        // top edge, a faint inner rim, over a desktop Windows or KWin blurs (or
        // that LiquidGlass draws).
        Rectangle {
            anchors.fill: parent
            visible: Ui.seeThrough
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0; color: Qt.rgba(1, 1, 1, Ui.light ? 0.4 : 0.13) }
                GradientStop { position: 0.35; color: Qt.rgba(1, 1, 1, Ui.light ? 0.12 : 0.03) }
                GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0.0) }
            }
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            visible: Ui.seeThrough
            radius: Math.max(0, parent.radius - 1)
            color: "transparent"
            border.width: 1
            border.color: Qt.rgba(1, 1, 1, Ui.light ? 0.5 : 0.16)
        }
        Rectangle {
            visible: Ui.seeThrough
            x: parent.radius; y: 1
            width: Math.max(0, parent.width - 2 * parent.radius); height: 1.5
            radius: 1
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: Qt.rgba(1, 1, 1, 0.0) }
                GradientStop { position: 0.5; color: Qt.rgba(1, 1, 1, 0.55) }
                GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0.0) }
            }
        }
    }

    // ------------------------------------------------------------ mosaic
    Shape {
        anchors.fill: parent
        visible: frame.kind === "mosaic"
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            fillColor: Ui.alpha(Ui.shell, Ui.look.opacity)
            strokeColor: frame.rimLit ? frame.rim : "transparent"
            strokeWidth: 2
            startX: 0; startY: -4
            PathLine { x: frame.width; y: -4 }
            PathLine { x: frame.width; y: frame.height - frame.cut }
            PathLine { x: frame.width - frame.cut; y: frame.height }
            PathLine { x: frame.cut; y: frame.height }
            PathLine { x: 0; y: frame.height - frame.cut }
            PathLine { x: 0; y: -4 }
        }
        // the joint around the tiles
        ShapePath {
            readonly property real j: 3
            fillColor: Ui.ground
            strokeColor: "transparent"
            startX: j; startY: -4
            PathLine { x: frame.width - 3; y: -4 }
            PathLine { x: frame.width - 3; y: frame.height - frame.cut - 1 }
            PathLine { x: frame.width - frame.cut - 1; y: frame.height - 3 }
            PathLine { x: frame.cut + 1; y: frame.height - 3 }
            PathLine { x: 3; y: frame.height - frame.cut - 1 }
            PathLine { x: 3; y: -4 }
        }
    }

    // ------------------------------------------------------------ console
    Item {
        anchors.fill: parent
        visible: frame.consoleOpen
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                id: plastic
                readonly property real small: 22
                readonly property real big: Math.max(22, Ui.look.frameRadius * 1.4)
                strokeColor: frame.rimLit ? frame.rim : Qt.darker(Ui.shell, 1.25)
                strokeWidth: 2
                fillGradient: LinearGradient {
                    x1: 0; y1: 0; x2: 0; y2: frame.height
                    GradientStop { position: 0; color: Qt.lighter(Ui.shell, 1.08) }
                    GradientStop { position: 1; color: Qt.darker(Ui.shell, 1.12) }
                }
                startX: 0; startY: -6
                PathLine { x: frame.width; y: -6 }
                PathLine { x: frame.width; y: frame.height - plastic.big }
                PathArc { x: frame.width - plastic.big; y: frame.height; radiusX: plastic.big; radiusY: plastic.big }
                PathLine { x: plastic.small; y: frame.height }
                PathArc { x: 0; y: frame.height - plastic.small; radiusX: plastic.small; radiusY: plastic.small }
                PathLine { x: 0; y: -6 }
            }
        }
        Rectangle {
            id: screen
            x: Ui.inset.side - 14; y: Ui.inset.top - 10
            width: parent.width - 2 * x
            height: Math.max(0, parent.height - y - Ui.inset.bottom + 4)
            radius: 10
            color: Ui.ground
            border.width: 6
            border.color: Ui.light ? "#4A4F5B" : "#10141A"
        }
        Item {
            id: keys
            readonly property color key: Ui.light ? "#3A3F4A" : "#12161C"
            readonly property color ink: Ui.alpha(Ui.shellInk, 0.7)
            y: parent.height - Ui.inset.bottom
            width: parent.width; height: Ui.inset.bottom

            component Press: Item {
                id: press
                property string name
                property string tip
                signal tapped()
                Accessible.role: Accessible.Button
                Accessible.name: tip
                Accessible.onPressAction: tapped()
                readonly property bool down: pressTap.pressed
                HoverHandler { id: pressHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { id: pressTap; onTapped: press.tapped() }
                Tip { target: press; shown: pressHover.hovered && press.tip.length > 0; above: true; text: press.tip }
            }
            // the pad: pages left and right, the page itself up and down
            Item {
                x: 34; y: 12; width: 64; height: 64
                Rectangle { x: 21; width: 22; height: 64; radius: 5; color: keys.key }
                Rectangle { y: 21; width: 64; height: 22; radius: 5; color: keys.key }
                Rectangle { anchors.centerIn: parent; width: 12; height: 12; radius: 6; color: Qt.lighter(keys.key, 1.35) }
                Press { x: 0; y: 21; width: 21; height: 22; tip: qsTr("Previous page"); onTapped: frame.turned(-1) }
                Press { x: 43; y: 21; width: 21; height: 22; tip: qsTr("Next page"); onTapped: frame.turned(1) }
                Press { x: 21; y: 0; width: 22; height: 21; tip: qsTr("Up"); onTapped: frame.scrolled(-1) }
                Press { x: 21; y: 43; width: 22; height: 21; tip: qsTr("Down"); onTapped: frame.scrolled(1) }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 34; spacing: 20
                Repeater {
                    model: [qsTr("Chat"), qsTr("Settings")]
                    Column {
                        id: slot
                        required property string modelData
                        required property int index
                        spacing: 5
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 40; height: 11; radius: 5.5; rotation: -22; color: Ui.mix(Ui.shell, Ui.shellInk, slotPress.down ? 0.5 : 0.32)
                            Press { id: slotPress; anchors.fill: parent; anchors.margins: -5; tip: slot.modelData; onTapped: slot.index ? frame.startPressed() : frame.selectPressed() }
                        }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: slot.modelData; color: keys.ink; font.pixelSize: Ui.px(10) }
                    }
                }
            }
            Repeater {
                model: [{ name: "B", at: 128, y: 28, tip: qsTr("Deny the top request") }, { name: "A", at: 76, y: 10, tip: qsTr("Allow the top request") }]
                Rectangle {
                    id: round
                    required property var modelData
                    x: keys.width - modelData.at; y: modelData.y
                    width: 44; height: 44; radius: 22
                    color: roundPress.down ? "#9C3519" : "#C04A2B"
                    border.width: 2; border.color: "#8A2F18"
                    scale: roundPress.down ? 0.94 : 1
                    Text { anchors.centerIn: parent; text: round.modelData.name; color: "#FFE6D2"; font.pixelSize: 20; font.family: Ui.headFont; font.weight: Font.Bold }
                    Press { id: roundPress; anchors.fill: parent; tip: round.modelData.tip; onTapped: round.modelData.name === "A" ? frame.pressedA() : frame.pressedB() }
                }
            }
        }
    }

    // ------------------------------------------------------------ the backdrop
    Pattern {
        id: pattern
        // clear of the round corners, but for the light, which follows them
        readonly property real pad: frame.consoleOpen ? 0 : frame.kind === "mosaic" ? 3 : kind === "light" ? 0 : Math.max(Ui.look.border, frame.radius * 0.3)
        visible: frame.shown && kind !== "none" && (frame.open || kind === "stars" || kind === "light")
        x: frame.consoleOpen ? screen.x + 6 : pad
        y: frame.consoleOpen ? screen.y + 6 : frame.kind === "panel" ? pad : 0
        width: Math.max(0, parent.width - 2 * x)
        height: Math.max(0, frame.consoleOpen ? screen.height - 12 : parent.height - y - pad)
        live: frame.live
        small: !frame.open
        topRadius: frame.kind === "panel" ? frame.radius : 0
        bottomRadius: frame.consoleOpen || frame.kind === "mosaic" ? 0 : frame.radius
        cut: frame.kind === "mosaic" ? Math.max(0, frame.cut - 1) : 0
    }
}
