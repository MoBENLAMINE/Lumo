import QtQuick

// An on/off switch.
Item {
    id: t
    property bool on: false
    signal toggled(bool on)

    // By keyboard and for screen readers.
    activeFocusOnTab: true
    Accessible.role: Accessible.CheckBox
    Accessible.name: parent && parent.title ? parent.title : ""
    Accessible.checked: on
    Accessible.onToggleAction: toggled(!on)
    Keys.onPressed: (e) => { if (e.key === Qt.Key_Space || e.key === Qt.Key_Return || e.key === Qt.Key_Enter) { e.accepted = true; toggled(!on) } }
    implicitWidth: 42
    implicitHeight: 24
    Rectangle {
        anchors.fill: parent
        radius: Ui.rc(height)
        border.width: t.activeFocus ? 2 : 0
        border.color: Ui.info
        color: t.on ? Ui.accent : toggleHover.hovered ? Ui.mix(Ui.track, Ui.text, 0.15) : Ui.track
        Behavior on color { ColorAnimation { duration: 150 } }
    }
    Rectangle {
        width: 18; height: 18; radius: Ui.rc(18); y: 3
        x: t.on ? t.width - width - 3 : 3
        color: t.on ? (Ui.accent.hslLightness > 0.65 ? Ui.accentInk : "white") : Ui.light ? "white" : Ui.text
        scale: toggleTap.pressed ? 0.9 : 1
        Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
        Behavior on scale { NumberAnimation { duration: 90 } }
    }
    HoverHandler { id: toggleHover; cursorShape: Qt.PointingHandCursor }
    TapHandler { id: toggleTap; onTapped: t.toggled(!t.on) }
}
