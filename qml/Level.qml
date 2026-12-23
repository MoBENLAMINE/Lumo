import QtQuick

// A level slider with an icon you can click (mute), for volume, microphone
// and brightness. Drag or click along it; the wheel nudges it. The theme draws
// it as a bar, a ringed knob, tiles, blocks, a metro line or a fader.
Item {
    id: level
    property string icon
    property real value: 0          // 0..max
    property real max: 100
    property bool muted: false
    property string label
    property bool iconClickable: true
    signal moved(real value)
    signal iconClicked()

    readonly property string kind: Ui.look.level
    readonly property real share: Math.max(0, Math.min(1, value / max))
    readonly property color tint: muted ? Ui.faint : Ui.accent

    implicitHeight: 36

    Rectangle {
        id: knob
        width: 32; height: 32; radius: Ui.rc(32)
        anchors.verticalCenter: parent.verticalCenter
        color: iconHover.hovered && level.iconClickable ? Ui.controlHover : Ui.control
        border.width: Ui.edgeWidth
        border.color: Ui.edge
        Icon { anchors.centerIn: parent; path: level.icon; size: 16; tint: level.muted ? Ui.faint : Ui.text }
        HoverHandler { id: iconHover; cursorShape: level.iconClickable ? Qt.PointingHandCursor : Qt.ArrowCursor }
        TapHandler { enabled: level.iconClickable; onTapped: level.iconClicked() }
    }
    Item {
        id: track
        anchors.left: knob.right; anchors.leftMargin: 10
        anchors.right: valueText.left; anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        height: 24
        readonly property real at: width * level.share

        // ---- bar, knob, line, fader: a track filled up to the value
        Rectangle {
            visible: ["diamonds", "blocks"].indexOf(level.kind) < 0
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: level.kind === "bar" ? 6 : level.kind === "fader" ? 8 : 4
            radius: height / 2
            color: level.kind === "fader" ? Ui.shell : Ui.track
            Rectangle {
                x: level.kind === "fader" ? 2 : 0; y: x
                width: Math.max(0, track.at - 2 * x); height: parent.height - 2 * y; radius: height / 2
                color: level.tint
            }
        }
        // ---- tiles and blocks: one after the other
        Row {
            id: steps
            visible: level.kind === "diamonds" || level.kind === "blocks"
            anchors.verticalCenter: parent.verticalCenter
            readonly property int count: Math.max(6, Math.floor(track.width / (level.kind === "blocks" ? 14 : 17)))
            Repeater {
                model: steps.visible ? steps.count : 0
                Item {
                    id: step
                    required property int index
                    readonly property bool lit: index < Math.round(level.share * steps.count)
                    width: track.width / steps.count; height: 16
                    Rectangle {
                        anchors.centerIn: parent
                        width: level.kind === "blocks" ? parent.width - 3 : 8.5
                        height: level.kind === "blocks" ? 14 : width
                        rotation: level.kind === "blocks" ? 0 : 45
                        antialiasing: true
                        color: step.lit ? level.tint : Ui.track
                    }
                }
            }
        }
        // ---- the line's stations
        Repeater {
            model: level.kind === "stations" ? 6 : 0
            Rectangle {
                required property int index
                x: track.width * index / 5 - width / 2
                anchors.verticalCenter: parent.verticalCenter
                width: 9; height: 9; radius: 4.5
                color: Ui.ground
                border.width: 2
                border.color: index / 5 <= level.share + 0.001 ? level.tint : Ui.mix(Ui.track, Ui.text, 0.2)
            }
        }
        // ---- the fader's marks
        Repeater {
            model: level.kind === "fader" ? 11 : 0
            Rectangle {
                required property int index
                x: track.width * index / 10 - 0.5; y: 0
                width: 1; height: index % 5 === 0 ? 5 : 3
                color: Ui.faint
            }
        }
        // ---- the handle
        Rectangle {
            id: handle
            visible: !steps.visible
            readonly property bool held: dragArea.pressed || trackHover.hovered
            x: Math.max(0, Math.min(track.width, track.at)) - width / 2
            anchors.verticalCenter: parent.verticalCenter
            width: level.kind === "fader" ? 14 : level.kind === "knob" ? 18 : level.kind === "stations" ? 15 : held ? 14 : 10
            height: level.kind === "fader" ? 22 : width
            radius: level.kind === "fader" ? 3 : width / 2
            color: level.kind === "knob" ? Ui.panel : level.kind === "stations" ? Ui.ground : level.kind === "fader" ? (Ui.light ? "#FFFFFF" : Ui.mix(Ui.control, Ui.text, 0.25)) : Ui.text
            border.width: level.kind === "stations" ? 4 : level.kind === "knob" || level.kind === "fader" ? 1 : 0
            border.color: level.kind === "stations" ? level.tint : Ui.mix(Ui.track, Ui.text, 0.15)
            Behavior on width { enabled: level.kind === "bar"; NumberAnimation { duration: 100 } }
            Rectangle {
                visible: level.kind === "knob" || level.kind === "fader"
                anchors.centerIn: parent
                width: level.kind === "fader" ? 2 : handle.held ? 12 : 10; height: level.kind === "fader" ? 14 : width; radius: width / 2
                color: level.tint
                Behavior on width { NumberAnimation { duration: 100 } }
            }
        }
        HoverHandler { id: trackHover; cursorShape: Qt.PointingHandCursor }
        MouseArea {
            id: dragArea
            anchors.fill: parent
            function set(x) { level.moved(Math.round(Math.max(0, Math.min(1, x / width)) * level.max)) }
            onPressed: (m) => set(m.x)
            onPositionChanged: (m) => { if (pressed) set(m.x) }
            onWheel: (w) => level.moved(Math.max(0, Math.min(level.max, level.value + (w.angleDelta.y > 0 ? 5 : -5))))
        }
    }
    Text {
        id: valueText
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(38, Ui.px(38))
        horizontalAlignment: Text.AlignRight
        text: level.label || Math.round(level.value) + "%"
        color: Ui.dim
        font.pixelSize: Ui.small
    }
}
