import QtQuick

// A PillButton that acts only after being held for a moment, for what a slip
// must not do. It fills up while you hold it; let go early and nothing happens.
PillButton {
    id: b
    property int holdMs: 900
    property real held: 0
    signal fired()

    primary: false
    clip: true

    Rectangle {
        x: 1; y: 1
        height: parent.height - 2
        width: Math.max(0, (parent.width - 2) * b.held)
        radius: b.radius
        color: b.tint
        opacity: 0.45
    }
    NumberAnimation { id: fill; target: b; property: "held"; from: 0; to: 1; duration: b.holdMs; onFinished: { b.held = 0; b.fired() } }
    onDownChanged: if (down) fill.start(); else { fill.stop(); held = 0 }
    // By keyboard, Space held down does the same.
    Keys.onPressed: (e) => { if (e.key === Qt.Key_Space) { e.accepted = true; if (!e.isAutoRepeat) fill.start() } }
    Keys.onReleased: (e) => { if (e.key === Qt.Key_Space && !e.isAutoRepeat) { e.accepted = true; fill.stop(); b.held = 0 } }
}
