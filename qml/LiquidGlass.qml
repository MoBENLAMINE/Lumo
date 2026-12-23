import QtQuick

// Liquid glass (Windows): what lies behind the island, bent at the rim, split
// into its colors there, lightly frosted and more vivid, with a rim that
// catches the light from the pointer. After liquid-glass-react.
// Size it like the visible part of the island.
Item {
    id: glass
    property bool active: false
    property real radius: 19
    property bool hung: true    // from the screen's edge; else it floats, round on every side
    // the pointer, in this item's coordinates, while it is over the island
    property bool pointerIn: false
    property point pointer: Qt.point(width / 2, height)
    // capture pace: faster while the island is open
    property int interval: 40
    // the backdrop is on screen: the island shows the glass, not KWin's/DWM's blur
    readonly property bool running: active && backdrop.available && backdrop.ready
    readonly property bool available: backdrop.available

    Backdrop {
        id: backdrop
        anchors.fill: parent
        active: glass.active && glass.width > 1 && glass.height > 1
        interval: glass.interval
    }
    ShaderEffectSource {
        id: backdropTexture
        sourceItem: backdrop
        hideSource: true
        live: true
        smooth: true
        visible: false
    }

    // the light comes from the pointer, or from just below the island
    readonly property vector2d light: {
        if (!pointerIn) return Qt.vector2d(0.35, 1.0).normalized()
        const v = Qt.vector2d(pointer.x - width / 2, pointer.y - height / 2)
        return v.length() > 1 ? v.normalized() : Qt.vector2d(0, 1)
    }

    ShaderEffect {
        anchors.fill: parent
        visible: glass.running
        property var source: backdropTexture
        property vector2d size: Qt.vector2d(width, height)
        property real radius: glass.radius
        property real hung: glass.hung ? 1 : 0
        property real bezel: Math.max(6, Math.min(28, Math.min(width, height + glass.radius * hung) * 0.4))
        property real refraction: Math.min(24, bezel * 0.9)
        property real aberration: 0.35
        property real frost: 3.0
        property real saturation: 1.45
        property real shine: Ui.light ? 0.35 : 0.6
        property vector2d light: glass.light
        fragmentShader: "qrc:/lumo/shaders/liquidglass.frag.qsb"
    }
}
