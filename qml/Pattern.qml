import QtQuick
import QtQuick.Shapes

// What the theme draws behind the island's content: a lamp's light, stars,
// zellige, a screen's lines, a grid, a metro map, orbits… Painted once, then
// only shown; the stars alone move, and only while `live`.
Item {
    id: pattern
    property string kind: Ui.look.pattern
    property real strength: Ui.look.patternStrength
    property bool live: false
    // where the light comes from: Lumo
    property point lamp: Qt.point(36, 32)
    // the zellige covers only this much, above the page
    property real head: height
    // painted this wide: Settings' window is wider than the island
    property bool small: false        // in the pill
    property real paintWidth: 720
    property real paintHeight: 900
    // the shape's own corners, which the light must follow: rounded, or cut by `cut`
    property real topRadius: 0
    property real bottomRadius: 0
    property real cut: 0
    function outline(w, h, top, bottom, cut) {
        if (w < 1 || h < 1) return [Qt.point(0, 0)]
        const most = Math.min(w, h) / 2, t = Math.min(top, most), b = Math.min(cut || bottom, most), pts = []
        // each corner from its centre, a quarter turn from `from`; a cut one has only its two ends
        const corner = (cx, cy, r, from, steps) => {
            for (let i = 0; i <= steps; i++) {
                const a = from + i / steps * Math.PI / 2
                pts.push(Qt.point(cx + r * Math.cos(a), cy + r * Math.sin(a)))
            }
        }
        corner(t, t, t, Math.PI, t > 0 ? 12 : 1)
        corner(w - t, t, t, -Math.PI / 2, t > 0 ? 12 : 1)
        corner(w - b, h - b, b, 0, cut ? 1 : 12)
        corner(b, h - b, b, Math.PI / 2, cut ? 1 : 12)
        pts.push(pts[0])
        return pts
    }
    readonly property bool painted: ["zellige", "screen", "dots", "grid", "network", "orbits", "waves"].indexOf(kind) >= 0
    clip: true

    // ---- a lamp: Lumo lights the page around it
    Shape {
        anchors.fill: parent
        visible: pattern.kind === "light"
        preferredRendererType: Shape.CurveRenderer   // smooth edges
        opacity: Math.min(1, pattern.strength * (Ui.light ? 0.5 : 0.42))
        ShapePath {
            strokeColor: "transparent"
            fillGradient: RadialGradient {
                centerX: pattern.lamp.x; centerY: pattern.lamp.y; focalX: centerX; focalY: centerY
                centerRadius: 300; focalRadius: 0
                GradientStop { position: 0; color: Ui.lumo }
                GradientStop { position: 0.35; color: Ui.alpha(Ui.lumo, 0.42) }
                GradientStop { position: 0.7; color: Ui.alpha(Ui.lumo, 0.1) }
                GradientStop { position: 1; color: Ui.alpha(Ui.lumo, 0) }
            }
            PathPolyline { path: pattern.outline(pattern.width, pattern.height, pattern.topRadius, pattern.bottomRadius, pattern.cut) }
        }
    }

    // ---- a night sky: star dust and a violet glow, drifting slowly
    Item {
        anchors.fill: parent
        visible: pattern.kind === "stars"
        opacity: Math.min(1, pattern.strength * 1.4)
        Shape {
            id: nebula
            visible: !pattern.small   // its edges would show around a pill's corners
            width: 520; height: 520
            y: parent.height * 0.5 - 260
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: 260; centerY: 260; focalX: 260; focalY: 260; centerRadius: 260
                    GradientStop { position: 0; color: "#527B5CFF" }
                    GradientStop { position: 0.5; color: "#267B5CFF" }
                    GradientStop { position: 1; color: "#007B5CFF" }
                }
                startX: 0; startY: 260
                PathArc { x: 520; y: 260; radiusX: 260; radiusY: 260 }
                PathArc { x: 0; y: 260; radiusX: 260; radiusY: 260 }
            }
            x: -width * 0.4 + (pattern.width - width * 0.2) * drift.value
            Pulse { id: drift; running: pattern.live && pattern.kind === "stars" && !Ui.reduceMotion; period: 48000 }
        }
        Repeater {
            model: pattern.kind === "stars" ? 46 : 0
            Rectangle {
                required property int index
                // scattered the same way every time: a fixed little sequence
                x: (index * 97 % 101) / 101 * pattern.width
                y: (index * 61 % 89) / 89 * pattern.height
                width: index % 7 === 0 ? 2 : 1.2
                height: width
                radius: width / 2
                color: Ui.light ? "#6B55B8" : index % 5 === 0 ? "#C9B8FF" : "white"
                opacity: 0.25 + (index % 4) * 0.15 + (twinkle.running ? (index % 2 ? 0.5 : -0.2) * twinkle.value : 0)
                Pulse {
                    id: twinkle
                    running: pattern.live && !Ui.reduceMotion && index % 3 === 0
                    period: 2800 + (index * 137) % 2000
                }
            }
        }
    }

    // ---- the others, painted as large as the island can be, so that nothing
    // is painted again while it springs to its size
    Item {
        width: pattern.width
        height: pattern.kind === "zellige" ? Math.min(pattern.head, pattern.height) : pattern.height
        visible: pattern.painted
        clip: true
        Canvas {
            id: canvas
            width: pattern.paintWidth; height: pattern.kind === "zellige" ? 200 : pattern.paintHeight
            opacity: Math.min(1, pattern.strength)
            readonly property var signature: [pattern.kind, Ui.look, Ui.accent]
            onSignatureChanged: requestPaint()
            onPaint: {
                const c = getContext("2d"), w = width, h = height
                c.reset()
                if (!pattern.painted) return
                const ink = Ui.alpha(Ui.text, Ui.light ? 0.10 : 0.09), tint = (k, a) => Ui.alpha(k, a)
                c.lineWidth = 1
                if (pattern.kind === "zellige") {
                    // eight-pointed stars and the crosses between them
                    const s = 34, colors = [Ui.shell, Ui.look.toned ? Ui.look.tones[1] : Ui.good, Ui.accent]
                    c.fillStyle = tint(Ui.shell, Ui.light ? 0.13 : 0.2); c.fillRect(0, 0, w, h)
                    for (let y = 0; y <= h + s; y += s) for (let x = 0; x <= w + s; x += s) {
                        const n = (x + y) / s
                        c.beginPath()
                        for (let i = 0; i < 16; i++) {
                            const r = i % 2 ? s * 0.33 : s * 0.46, a = i * Math.PI / 8
                            c.lineTo(x + Math.cos(a) * r, y + Math.sin(a) * r)
                        }
                        c.closePath()
                        c.fillStyle = tint(colors[n % 2 ? 0 : (n % 4 === 0 ? 1 : 0)], Ui.light ? 0.2 : 0.42); c.fill()
                        c.strokeStyle = tint(Ui.ground, 0.9); c.lineWidth = 1.4; c.stroke()
                        c.beginPath(); c.moveTo(x + s / 2, y + s / 2 - 6); c.lineTo(x + s / 2 + 6, y + s / 2); c.lineTo(x + s / 2, y + s / 2 + 6); c.lineTo(x + s / 2 - 6, y + s / 2); c.closePath()
                        c.fillStyle = tint(Ui.accent, Ui.light ? 0.22 : 0.3); c.fill()
                    }
                } else if (pattern.kind === "screen") {
                    c.fillStyle = tint(Ui.text, 0.07)
                    for (let y = 0; y < h; y += 3) c.fillRect(0, y, w, 1)
                } else if (pattern.kind === "dots") {
                    c.fillStyle = tint(Ui.text, 0.22)
                    for (let y = 9; y < h; y += 18) for (let x = 9; x < w; x += 18) { c.beginPath(); c.arc(x, y, 1, 0, 2 * Math.PI); c.fill() }
                } else if (pattern.kind === "grid") {
                    c.strokeStyle = tint(Ui.text, 0.2)
                    for (let x = 0.5; x < w; x += 24) { c.beginPath(); c.moveTo(x, 0); c.lineTo(x, h); c.stroke() }
                    for (let y = 0.5; y < h; y += 24) { c.beginPath(); c.moveTo(0, y); c.lineTo(w, y); c.stroke() }
                } else if (pattern.kind === "network") {
                    const lines = [[Ui.info, [[-10, 90], [130, 90], [260, 220], [260, 900]]], [Ui.good, [[-10, 380], [180, 380], [380, 180], [740, 180]]],
                                   [Ui.bad, [[420, -10], [420, 130], [600, 310], [600, 910]]], [Ui.warn, [[-10, 640], [330, 640], [520, 450], [740, 450]]]]
                    c.lineWidth = 5; c.lineJoin = "round"
                    for (const l of lines) {
                        c.strokeStyle = tint(l[0], 0.3); c.beginPath()
                        l[1].forEach((q, i) => i ? c.lineTo(q[0], q[1]) : c.moveTo(q[0], q[1])); c.stroke()
                        c.fillStyle = Ui.ground
                        for (const q of l[1].slice(1, -1)) { c.lineWidth = 2; c.beginPath(); c.arc(q[0], q[1], 5, 0, 2 * Math.PI); c.fill(); c.stroke(); c.lineWidth = 5 }
                    }
                } else if (pattern.kind === "orbits") {
                    const cx = pattern.width * 0.5, cy = -40
                    c.strokeStyle = tint(Ui.text, 0.16); c.lineWidth = 1
                    for (let r = 150; r < Math.max(980, w); r += 92) { c.beginPath(); c.arc(cx, cy, r, 0, 2 * Math.PI); c.stroke() }
                    const planets = [[242, 0.5, 5, Ui.accent], [334, 2.35, 8, Ui.info], [518, 1.0, 6, Ui.good], [702, 2.0, 10, Ui.accent]]
                    for (const q of planets) { c.fillStyle = tint(q[3], 0.45); c.beginPath(); c.arc(cx + Math.cos(q[1]) * q[0], cy + Math.sin(q[1]) * q[0], q[2], 0, 2 * Math.PI); c.fill() }
                } else {   // waves
                    c.strokeStyle = tint(Ui.accent, 0.34); c.lineWidth = 1.4
                    for (let y = 26; y < h; y += 26) {
                        c.beginPath()
                        for (let x = 0; x <= w; x += 6) { const v = y + Math.sin(x / 46 + y / 40) * 7; x ? c.lineTo(x, v) : c.moveTo(x, v) }
                        c.stroke()
                    }
                }
            }
        }
    }
}
