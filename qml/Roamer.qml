import QtQuick
import QtQuick.Window

// Lumo out of its island: standing at the bottom of the screen, above the
// taskbar. Drag it along, click it to open the island. Now and then it takes a
// few steps. Off until you turn it on; Wayland lets no window place itself, so
// only Windows has it.
Window {
    id: win
    property string mood: "idle"
    property string head: ""
    property string outfit: ""
    transientParent: null
    signal opened()

    readonly property real room: Screen.desktopAvailableWidth - width
    property real place: options.roamX      // 0 (left) to 1 (right)
    property bool walking: walk.running

    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus | Qt.NoDropShadowWindowHint
    color: "transparent"
    width: 92; height: 92
    x: Screen.virtualX + Math.round(room * place)
    y: Screen.virtualY + Screen.desktopAvailableHeight - height + 4
    visible: shell.windows && options.roam && !(prefs.hideOnFullscreen && activeWindow.fullscreen)
    title: qsTr("Lumo on the desktop")

    NumberAnimation { id: walk; target: win; property: "place"; easing.type: Easing.InOutSine }
    Timer {
        // a few steps, once in a while, when nothing needs Lumo
        running: win.visible && !Ui.reduceMotion && win.mood === "idle" && !drag.active
        interval: 45000
        repeat: true
        onTriggered: {
            const to = Math.max(0, Math.min(1, win.place + (Math.random() - 0.5) * 0.2))
            walk.duration = Math.max(600, Math.abs(to - win.place) * win.room * 14)
            walk.to = to
            walk.start()
        }
    }

    Mascot {
        id: lumo
        size: 56
        tiny: true   // still while Claude works: it stands there for hours
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 6
        color: Ui.lumo
        mood: win.mood
        head: win.head
        outfit: win.outfit
        badge: win.mood === "alert" || win.mood === "waiting"
        // It moves only while something happens; at rest it just blinks.
        alive: win.visible && (win.walking || win.mood === "working" || win.mood === "alert" || win.mood === "happy" || hover.hovered)
        blinks: win.visible
        rotation: win.walking ? 3 : 0
    }
    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: win.opened() }
    TapHandler { acceptedButtons: Qt.RightButton; onTapped: options.roam = false }
    DragHandler {
        id: drag
        target: null
        property real from: 0
        yAxis.enabled: false
        onActiveChanged: {
            if (active) { walk.stop(); from = win.place }
            else options.roamX = win.place
        }
        // The window follows, so the pointer hardly moves inside it: add up the steps.
        onCentroidChanged: if (active) win.place = Math.max(0, Math.min(1, win.place + (centroid.position.x - centroid.pressPosition.x) / Math.max(1, win.room)))
    }
}
