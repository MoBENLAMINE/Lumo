import QtQuick
import "Themes.js" as Themes

// A theme in miniature, drawn from its choices alone (Themes.js): its island
// under the edge of a screen, with its corners, its pages and its colors.
Item {
    id: t
    property var spec: Themes.resolve({}, true)
    property bool still: true
    readonly property color ground: solid(spec.bg)
    readonly property bool handheld: spec.frame === "console"
    readonly property bool mosaic: spec.frame === "mosaic"
    readonly property bool side: spec.nav === "side"
    readonly property bool below: spec.nav === "words" || spec.nav === "dock"
    function solid(c) { return Themes.over(String(c), String(spec.bg)) }
    function tone(i) { return solid(spec.toned ? spec.tones[i] : spec.card) }
    clip: true

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: t.spec.dark ? "#2A3752" : "#CFE0EE" }
            GradientStop { position: 1; color: t.spec.dark ? "#3A2B4A" : "#F0DDD6" }
        }
    }
    // the frame
    Rectangle {
        id: shape
        readonly property real over: t.spec.frame === "panel" ? 0 : radius
        x: 12; y: t.spec.frame === "panel" ? 7 : -over
        width: parent.width - 24
        height: parent.height - 9 - y
        radius: t.mosaic ? 0 : t.handheld ? 12 : Math.min(18, t.spec.frameRadius * 0.45)
        color: t.handheld || t.mosaic ? t.solid(t.spec.shell) : t.ground
        opacity: t.spec.seeThrough ? Math.max(0.78, t.spec.opacity) : 1
        border.width: t.handheld || t.mosaic ? 0 : t.spec.border > 1 ? 2 : t.spec.border
        border.color: t.solid(t.spec.line)
    }
    Rectangle {
        id: face
        x: shape.x + (t.handheld ? 7 : t.mosaic ? 2 : 0)
        y: t.handheld ? 5 : t.spec.frame === "panel" ? shape.y : 0
        width: parent.width - 2 * x
        height: shape.y + shape.height - y - (t.handheld ? 19 : t.mosaic ? 2 : 0)
        radius: t.handheld ? 3 : 0
        color: t.handheld || t.mosaic ? t.ground : "transparent"
        clip: true
        // a hint of the backdrop
        Repeater {
            model: ["zellige", "dots", "grid", "network", "orbits", "waves", "stars", "screen"].indexOf(t.spec.pattern) >= 0 ? 12 : 0
            Rectangle {
                required property int index
                x: t.spec.pattern === "stars" ? (index * 53) % face.width : index * 12 + 2; y: t.spec.pattern === "stars" ? (index * 31) % face.height : 2 + (index % 2) * 9
                width: t.spec.pattern === "zellige" ? 9 : 2; height: width
                rotation: 45
                color: t.spec.pattern === "zellige" ? t.solid(index % 3 ? t.spec.shell : t.spec.accent) : t.solid(t.spec.text)
                opacity: 0.35 * t.spec.patternStrength + 0.1
            }
        }
        // Lumo and its title
        Rectangle { id: lumo; x: 8; y: 6; width: 13; height: 12; radius: 4; color: t.spec.lumoColor || t.spec.accent
            Rectangle { x: 2; y: 3; width: 9; height: 6; radius: 2.5; color: "#0C0C12"
                Rectangle { x: 2; y: 1.5; width: 1.6; height: 3; radius: 0.8; color: "white" }
                Rectangle { x: 5.4; y: 1.5; width: 1.6; height: 3; radius: 0.8; color: "white" } } }
        Rectangle { x: 26; y: 8; width: 34; height: 3; radius: 1.5; color: t.solid(t.spec.text) }
        Rectangle { x: 26; y: 13; width: 22; height: 2.5; radius: 1.2; color: t.solid(t.spec.dim); opacity: 0.8 }
        // the pages
        Repeater {
            model: 5
            Rectangle {
                required property int index
                readonly property real u: (face.width - 16) / 5
                readonly property bool on: index === 0
                x: t.side ? 6 : 8 + index * u + (["rail", "tabs", "keys", "words"].indexOf(t.spec.nav) >= 0 ? 0 : u / 2 - width / 2)
                y: t.side ? 23 + index * 8 : t.below ? face.height - 8 : t.spec.nav === "orbit" ? 22 + 3 * Math.sin((index + 0.5) / 5 * Math.PI) : 23
                width: t.side ? 5 : t.spec.nav === "tabs" || t.spec.nav === "keys" ? u - 2 : t.spec.nav === "rail" ? (on ? u : 4) : t.spec.nav === "words" ? 12 : t.spec.nav === "dock" ? 9 : 6
                height: t.spec.nav === "words" ? 2.5 : t.spec.nav === "rail" || t.side || t.spec.nav === "dock" ? 5 : 6
                radius: ["stars", "tabs"].indexOf(t.spec.nav) >= 0 ? 0.5 : t.spec.nav === "keys" ? 1.5 : height / 2
                rotation: t.spec.nav === "stars" ? 45 : 0
                color: on ? t.spec.accent : t.solid(t.spec.dim)
                opacity: on ? 1 : 0.55
            }
        }
        // two cards
        Repeater {
            model: 3
            Rectangle {
                id: card
                required property int index
                readonly property real h: (face.height - start - (t.below ? 12 : 5)) / 3 - gap
                readonly property real start: t.below ? 22 : t.side ? 22 : 33
                readonly property real gap: Math.max(1, t.spec.gap * 0.3)
                visible: h > 5
                x: t.side ? 16 : 7; y: start + index * (h + gap)
                width: face.width - x - 7; height: h
                radius: Math.min(h / 2, t.spec.radius * 0.35)
                color: t.tone([0, 2, 1][index])
                border.width: t.spec.outline > 0 ? 1 : 0
                border.color: t.solid(t.spec.line)
                Rectangle { x: 6; anchors.verticalCenter: parent.verticalCenter; width: card.width * 0.4; height: 2.5; radius: 1.2; color: t.solid(t.spec.text); opacity: 0.85 }
                Rectangle { anchors.right: parent.right; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter; width: 12; height: 4; radius: t.spec.buttons === "round" ? 2 : 0.5; color: t.solid([t.spec.info, t.spec.warn, t.spec.good][card.index]) }
            }
        }
    }
    // the console's buttons
    Item {
        visible: t.handheld
        x: shape.x; y: shape.y + shape.height - 17; width: shape.width; height: 14
        Rectangle { x: 12; y: 4; width: 12; height: 4; color: "#12161C" }
        Rectangle { x: 16; y: 0; width: 4; height: 12; color: "#12161C" }
        Rectangle { x: parent.width - 32; y: 4; width: 8; height: 8; radius: 4; color: "#C04A2B" }
        Rectangle { x: parent.width - 20; y: 0; width: 8; height: 8; radius: 4; color: "#C04A2B" }
    }
}
