import QtQuick
import QtQuick.Shapes
import "Clothes.js" as Clothes

// Nilo: a small glowing companion, a cousin of Claude's own Clawd. A glossy,
// blocky body in the agent's colour with little nubs and four stubby legs, and
// a wide dark screen for a face, where living eyes and a mouth are drawn in
// light. Each mood changes the shape and the colour of that light, and the same
// light runs along the edge of the body, around the screen and on the floor.
//
// Everything is plain scene-graph items moved by Animators, so it stays smooth
// when the GUI thread is busy, and every loop stops when `alive` is false
// (0 % CPU while hidden). Clothes share the same s × s coordinates (Outfit.qml).
Item {
    id: mascot

    property real size: 32
    property color color: Ui.nilo
    // idle | working | alert | happy | sad | waiting | dizzy
    property string mood: "idle"
    property bool alive: true
    // Small, Nilo breathes by less than a pixel: not worth redrawing the screen
    // sixty times a second for as long as Claude works.
    property bool tiny: size < 40
    // Blink now and then even when not alive: a few frames every few seconds.
    property bool blinks: false
    // Where to look, in Nilo's own coordinates; null lets the eyes wander.
    property var lookAt: null

    // What Nilo wears, on its head and on its body (see Outfit.qml); "" for nothing.
    property string head: ""
    property string outfit: ""
    signal wardrobeRequested()

    // Music is playing: dance on its beat (Beat.cpp), a different move every
    // two bars, as big as the beat is hard.
    property bool dancing: false
    property string move: "bob"
    property bool pumping: false        // the arm is up, pumping to the beat
    // The pose the next beat moves to.
    property real danceAngle: 0
    property real danceX: 0
    property real danceY: 0
    property real danceSquash: 0
    property real danceArm: 0
    property int beatMs: 500
    readonly property var danceMoves: ["bob", "sway", "step", "hop", "arms", "sway", "step", "bob"]

    Connections {
        // Not tied to `alive`: the small Nilo in the resting pill is still but dances.
        target: mascot.dancing && !Ui.reduceMotion && typeof beat !== "undefined" ? beat : null
        function onBeat(index, strength, period) { mascot.danceBeat(index, strength, period) }
    }
    onDancingChanged: if (!dancing) settle()

    function danceBeat(index, strength, period) {
        if (spin.running || mascot.face === "dizzy")
            return
        // A new move every two bars; soft music gets the gentle ones.
        if (index % 8 === 0) {
            const gentle = strength < 0.4
            let next = move
            for (let tries = 0; tries < 6 && next === move; ++tries) {
                next = danceMoves[Math.floor(Math.random() * danceMoves.length)]
                if (gentle && (next === "hop" || next === "arms")) next = move
            }
            move = next
            // Now and then, a twirl to start the phrase.
            if (index > 0 && index % 16 === 0 && strength > 0.7 && Math.random() < 0.35) {
                spin.restart()
                return
            }
        }
        const a = Math.max(0.35, Math.min(1, strength))
        const side = index % 2 ? 1 : -1
        let angle = 0, x = 0, y = 0, squashBy = 0.1 * a, arm = 0
        switch (move) {
        case "sway": angle = side * 9 * a; squashBy = 0.05 * a; break
        case "step": x = side * 0.07 * size * a; angle = side * 3 * a; squashBy = 0.08 * a; break
        case "hop": y = -size * (strength >= 0.45 ? 0.1 + 0.12 * a : 0.05); squashBy = 0.12 * a; break
        case "arms": arm = side > 0 ? -80 : -20; angle = side * 4 * a; squashBy = 0.07 * a; break
        default: squashBy = 0.13 * a   // bob: a nod of the whole body
        }
        pumping = move === "arms"
        beatMs = Math.max(250, Math.min(900, period))
        danceAngle = angle; danceX = x; danceY = y; danceSquash = squashBy; danceArm = arm
        if (tiny) danceSteps.begin(); else danceAnim.restart()
    }
    function settle() {
        pumping = false
        danceAngle = 0; danceX = 0; danceY = 0; danceSquash = 0; danceArm = 0
        beatMs = 500
        if (tiny) danceSteps.begin(); else danceAnim.restart()
    }

    // In the small island Nilo dances as long as the music plays: a few poses
    // for each beat, where the animation below would redraw at the full rate.
    Timer {
        id: danceSteps
        property int at: 0
        property var from: [0, 0, 0]
        readonly property var turn: [0.6, 1.1, 1, 1]
        readonly property var bounce: [0.7, 1, 0.4, 0]
        interval: Math.max(60, mascot.beatMs * 0.16)
        repeat: true
        function begin() {
            danceAnim.stop()
            from = [swayTurn.angle, groove.x, waveArm.rotation]
            at = 0
            pose()
            restart()
        }
        function pose() {
            const t = turn[at], b = bounce[at], mid = (a, z) => a + (z - a) * t
            swayTurn.angle = mid(from[0], mascot.danceAngle)
            groove.x = mid(from[1], mascot.danceX)
            waveArm.rotation = mid(from[2], mascot.danceArm)
            groove.y = mascot.danceY * b
            beatScale.yScale = 1 - mascot.danceSquash * b
            beatScale.xScale = 1 + mascot.danceSquash * 0.6 * b
        }
        onTriggered: { ++at; pose(); if (at === 3) stop() }
    }
    ParallelAnimation {
        id: danceAnim
        NumberAnimation { target: swayTurn; property: "angle"; to: mascot.danceAngle; duration: mascot.beatMs * 0.45; easing.type: Easing.OutBack }
        NumberAnimation { target: groove; property: "x"; to: mascot.danceX; duration: mascot.beatMs * 0.4; easing.type: Easing.OutQuad }
        SequentialAnimation {
            NumberAnimation { target: groove; property: "y"; to: mascot.danceY; duration: mascot.beatMs * 0.35; easing.type: Easing.OutQuad }
            NumberAnimation { target: groove; property: "y"; to: 0; duration: mascot.beatMs * 0.5; easing.type: Easing.OutBounce }
        }
        SequentialAnimation {
            ParallelAnimation {
                NumberAnimation { target: beatScale; property: "yScale"; to: 1 - mascot.danceSquash; duration: mascot.beatMs * 0.18; easing.type: Easing.OutQuad }
                NumberAnimation { target: beatScale; property: "xScale"; to: 1 + mascot.danceSquash * 0.6; duration: mascot.beatMs * 0.18; easing.type: Easing.OutQuad }
            }
            ParallelAnimation {
                NumberAnimation { target: beatScale; property: "yScale"; to: 1; duration: mascot.beatMs * 0.7; easing.type: Easing.OutBack }
                NumberAnimation { target: beatScale; property: "xScale"; to: 1; duration: mascot.beatMs * 0.7; easing.type: Easing.OutBack }
            }
        }
        NumberAnimation { target: waveArm; property: "rotation"; to: mascot.danceArm; duration: mascot.beatMs * 0.4; easing.type: Easing.OutBack }
    }

    // A "!" badge on the corner: something needs you.
    property bool badge: false

    signal poked()

    // Claude finished: a jump with a full spin, then a wink.
    function celebrate() { spin.restart(); winkLater.restart() }
    Timer { id: winkLater; interval: 760; onTriggered: mascot.wink() }

    // A passing expression over the mood: "wink", "love", "yawn".
    property string expression: ""
    function express(name, ms) {
        expression = name
        expressionTimer.interval = ms
        expressionTimer.restart()
    }
    Timer { id: expressionTimer; onTriggered: mascot.expression = "" }
    function wink() { express("wink", 900); winked() }
    signal winked()

    // Rest the pointer on Nilo for a moment and it loves it (when `pettable`).
    property bool pettable: false
    signal petted()
    // Poked too often: it's dizzy for a few seconds.
    signal gotDizzy()
    // Hello: the right arm rises and waves three times.
    function wave() { waveAnim.restart() }
    property bool waving: false

    width: size
    height: size

    // idle | working | thinking | alert | happy | sad | waiting | sleeping,
    // and the passing ones: dizzy, annoyed, wink, love, yawn
    readonly property string face: dizzyTimer.running ? "dizzy" : expression !== "" ? expression
                                 : annoyed && mood !== "happy" ? "annoyed" : mood
    property int pokes: 0
    property bool annoyed: false

    // The light the face is drawn with.
    readonly property color light: face === "working" ? "#8FE3FF"
                                 : face === "thinking" ? "#C4B8FF"
                                 : face === "alert" ? "#FFC85C"
                                 : face === "sad" ? "#8FB0FF"
                                 : face === "love" ? "#FF7AA8"
                                 : face === "sleeping" ? "#9AA9C2"
                                 : "#EEF8FF"
    // The same, as the eyes and the mouth are drawn; and as it spills on the body.
    readonly property color ink: mixed(light, "#FFFFFF", 0.12)
    readonly property color glow: face === "happy" ? "#6FE3A5" : light != "#eef8ff" ? light : mixed(color, "#FFFFFF", 0.42)
    readonly property color auraColor: face === "happy" ? "#6FE3A5" : light != "#eef8ff" ? light : mixed(color, "#FFD9B0", 0.45)
    readonly property color shade: "#2A0D06"

    function mixed(a, b, k) { a = Qt.color(a); b = Qt.color(b); return Qt.rgba(a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k, 1) }
    function faded(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }

    // How the clothes dress the nubs and the legs (Clothes.js).
    readonly property var sleeve: (Clothes.outfits[outfit] || {}).arm || null
    readonly property var trousers: (Clothes.outfits[outfit] || {}).leg || null

    function poke() {
        pokes += 1
        pokeReset.restart()
        squash.restart()
        annoyed = true
        annoyedTimer.restart()
        if (pokes >= 5) {
            pokes = 0
            dizzyTimer.restart()
            gotDizzy()
        }
        poked()
    }

    Timer { id: pokeReset; interval: 2500; onTriggered: mascot.pokes = 0 }
    Timer { id: annoyedTimer; interval: 1600; onTriggered: mascot.annoyed = false }
    Timer { id: dizzyTimer; interval: 2600 }

    // ------------------------------------------------------------ ground shadow
    // Only where Nilo is big enough to stand on something.
    Rectangle {
        visible: mascot.size >= 34
        width: mascot.size * 0.62
        height: Math.max(3, mascot.size * 0.08)
        radius: height / 2
        x: (mascot.width - width) / 2
        y: mascot.height - height * 0.35
        color: "black"
        opacity: 0.32
        // smaller while Nilo is up in the air
        scale: 1 + hop.y / mascot.size
    }
    // Nilo's light on that floor
    Glow {
        visible: mascot.size >= 34
        width: mascot.size * 0.84; height: width
        x: (mascot.width - width) / 2; y: mascot.size * 0.975 - height / 2
        tint: mascot.glow; strength: 0.42
        transform: Scale { origin.y: mascot.size * 0.42; yScale: 0.13 }
    }

    // A round light, fading out: no hard edge.
    component Glow: Shape {
        id: light
        property color tint: "white"
        property real strength: 0.3
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"
            fillGradient: RadialGradient {
                centerX: light.width / 2; centerY: light.height / 2; centerRadius: Math.max(1, light.width / 2)
                focalX: centerX; focalY: centerY
                GradientStop { position: 0; color: mascot.faded(light.tint, light.strength) }
                GradientStop { position: 1; color: mascot.faded(light.tint, 0) }
            }
            startX: 0; startY: light.height / 2
            PathArc { x: light.width; y: light.height / 2; radiusX: light.width / 2; radiusY: light.height / 2 }
            PathArc { x: 0; y: light.height / 2; radiusX: light.width / 2; radiusY: light.height / 2 }
        }
    }

    // A side nub in its sleeve; `out` is +1 on the right.
    component Nub: Item {
        id: nub
        property int out: 1
        property real u: mascot.size / 100
        property real reach: 14
        width: reach * u; height: 14 * u
        Rectangle {
            readonly property real more: mascot.sleeve && mascot.sleeve.c ? nub.u : 0
            x: -more; y: -more
            width: parent.width + more; height: parent.height + 2 * more
            radius: 5 * nub.u
            color: mascot.sleeve && mascot.sleeve.c ? mascot.sleeve.c : mascot.mixed(mascot.color, mascot.shade, 0.08)
            antialiasing: true
        }
        Rectangle {
            visible: !!mascot.sleeve && !!mascot.sleeve.cuff
            x: nub.out < 0 ? -1.2 * nub.u : nub.width - 4.2 * nub.u
            y: -1.2 * nub.u; width: 5.4 * nub.u; height: 16.4 * nub.u; radius: 2.2 * nub.u
            color: mascot.sleeve && mascot.sleeve.cuff ? mascot.sleeve.cuff : "transparent"
            antialiasing: true
        }
        // a cloth tied around the right one
        Loader {
            active: nub.out > 0 && !!mascot.sleeve && !!mascot.sleeve.band
            sourceComponent: Item {
                Rectangle { x: nub.width - 9 * nub.u; y: 2.2 * nub.u; width: 10.4 * nub.u; height: 6.6 * nub.u; radius: 1.6 * nub.u; color: mascot.sleeve.band; antialiasing: true }
                Rectangle { x: nub.width - 0.5 * nub.u; y: 7 * nub.u; width: 3.4 * nub.u; height: 7.5 * nub.u; radius: nub.u; rotation: -32; color: mascot.sleeve.band; antialiasing: true }
            }
        }
    }

    // ------------------------------------------------------------ body
    Item {
        id: holder
        anchors.fill: parent
        transformOrigin: Item.Bottom

        // aura: Nilo glows in its own colour, brighter when something happens
        Item {
            id: aura
            z: -2
            anchors.fill: parent
            readonly property bool lively: mascot.face === "working" || mascot.face === "alert" || mascot.face === "happy"
            Glow {
                x: -mascot.size * 0.24; y: -mascot.size * 0.26
                width: mascot.size * 1.48; height: width
                tint: mascot.auraColor; strength: 0.34
            }
            scale: 1 + 0.08 * swell.value
            Pulse {
                id: swell
                running: mascot.alive && aura.lively && !(mascot.tiny && mascot.face === "working")
                period: mascot.face === "alert" ? 840 : 1800
            }
        }

        // what is worn behind the body: a pack, a sword, a cape, a scarf
        Outfit { z: -1; s: mascot.size; name: mascot.outfit; depth: "back" }
        Outfit { z: -1; s: mascot.size; name: mascot.head; half: "head"; depth: "back" }

        // little nubs on both sides (the right one rises to wave)
        Repeater {
            model: 2
            Nub {
                required property int index
                readonly property bool up: mascot.face === "happy" || mascot.face === "love"
                visible: !(index === 1 && (mascot.waving || mascot.pumping))
                z: -0.5
                out: index === 0 ? -1 : 1
                reach: up || (mascot.face === "alert" && index === 1) ? 15.5 : 14
                x: (index === 1 ? 86 : up ? -1.5 : 0) * u
                y: (mascot.face === "sad" ? 53 : 50) * u
                transformOrigin: index === 0 ? Item.Right : Item.Left
                rotation: up ? out * 14 : mascot.face === "alert" && index === 1 ? -20 : 0
                Behavior on rotation { NumberAnimation { duration: 180; easing.type: Easing.OutBack } }
                Behavior on y { NumberAnimation { duration: 180 } }
            }
        }
        // four stubby legs, Clawd-style, in their trousers and shoes
        Repeater {
            model: [20, 34, 57, 71]
            Item {
                id: leg
                required property var modelData
                readonly property real u: mascot.size / 100
                readonly property var wear: mascot.trousers || ({})
                readonly property real to: wear.to || 1
                z: -0.5
                x: modelData * u
                Rectangle { y: 80 * leg.u; width: 9 * leg.u; height: 17 * leg.u; radius: 3.3 * leg.u; color: mascot.mixed(mascot.color, mascot.shade, 0.18); antialiasing: true }
                Rectangle { visible: !!leg.wear.c; x: -0.8 * leg.u; y: 79 * leg.u; width: 10.6 * leg.u; height: (1 + 17 * leg.to) * leg.u; radius: 2.2 * leg.u; color: leg.wear.c || "transparent"; antialiasing: true }
                Rectangle { visible: !!leg.wear.hem; x: -1.6 * leg.u; y: (79 + 16 * leg.to) * leg.u; width: 12.2 * leg.u; height: 3.4 * leg.u; radius: 1.6 * leg.u; color: leg.wear.hem || "transparent"; antialiasing: true }
                Rectangle { visible: !!leg.wear.shoe; x: -1.2 * leg.u; y: (leg.wear.low ? 92.5 : 89.5) * leg.u; width: 11.4 * leg.u; height: (leg.wear.low ? 5 : 8) * leg.u; radius: 2.6 * leg.u; color: leg.wear.shoe || "transparent"; antialiasing: true }
                Rectangle { visible: !!leg.wear.sole; x: -1.4 * leg.u; y: 95.4 * leg.u; width: 11.8 * leg.u; height: 2.2 * leg.u; radius: 1.1 * leg.u; color: leg.wear.sole || "transparent"; antialiasing: true }
            }
        }

        // the waving arm, pivoting at the body's right edge
        Nub {
            id: waveArm
            z: 1
            visible: mascot.waving || mascot.pumping
            x: 0.88 * mascot.size
            y: 0.5 * mascot.size
            reach: 26
            transformOrigin: Item.Left
        }
        SequentialAnimation {
            id: waveAnim
            PropertyAction { target: mascot; property: "waving"; value: true }
            NumberAnimation { target: waveArm; property: "rotation"; from: 0; to: -55; duration: 220; easing.type: Easing.OutBack }
            SequentialAnimation {
                loops: 3
                NumberAnimation { target: waveArm; property: "rotation"; to: -100; duration: 170; easing.type: Easing.InOutSine }
                NumberAnimation { target: waveArm; property: "rotation"; to: -45; duration: 170; easing.type: Easing.InOutSine }
            }
            NumberAnimation { target: waveArm; property: "rotation"; to: 0; duration: 220; easing.type: Easing.InQuad }
            PropertyAction { target: mascot; property: "waving"; value: false }
        }

        Rectangle {
            id: body
            readonly property real u: mascot.size / 100
            x: 5.5 * u; y: 3.5 * u
            width: 89 * u; height: 82.5 * u
            radius: 24 * u
            antialiasing: true
            gradient: Gradient {
                GradientStop { position: 0; color: mascot.mixed(mascot.color, "#FFFFFF", 0.17) }
                GradientStop { position: 0.55; color: mascot.color }
                GradientStop { position: 1; color: mascot.mixed(mascot.color, mascot.shade, 0.22) }
            }
            // the light of the screen on the body, and along its edge
            Glow {
                visible: mascot.size >= 30
                anchors.centerIn: parent
                width: parent.width; height: width
                tint: mascot.glow; strength: 0.24
                transform: Scale { origin.y: body.width / 2; yScale: 0.9 }
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: 0.4 * body.u
                radius: parent.radius - anchors.margins
                color: "transparent"
                antialiasing: true
                border.width: Math.max(1, 1.5 * body.u)
                border.color: mascot.faded(mascot.mixed(mascot.glow, "#FFFFFF", 0.3), 0.34)
                Behavior on border.color { ColorAnimation { duration: 200 } }
            }
            // gloss
            Rectangle {
                x: 14 * body.u; y: 4.5 * body.u
                width: 26 * body.u; height: 7 * body.u
                radius: height / 2
                rotation: -9
                color: "white"
                opacity: 0.33
                antialiasing: true
            }
        }

        // what is worn on the body, under the screen: a tunic, a belt
        Outfit { s: mascot.size; name: mascot.outfit; depth: "body" }
        Outfit { s: mascot.size; name: mascot.head; half: "head"; depth: "body" }

        // ------------------------------------------------------------ face screen
        Rectangle {
            id: visor
            x: mascot.size * 0.13
            y: mascot.size * 0.22
            width: mascot.size * 0.74
            height: mascot.size * 0.48
            radius: mascot.size * 0.215
            antialiasing: true
            gradient: Gradient {
                GradientStop { position: 0; color: "#1C1C26" }
                GradientStop { position: 1; color: "#09090E" }
            }
            border.width: Math.max(1, mascot.size * 0.015)
            border.color: mascot.faded(mascot.glow, 0.72)
            Behavior on border.color { ColorAnimation { duration: 200 } }

            // blush, when happy
            Repeater {
                model: 2
                Rectangle {
                    required property int index
                    width: mascot.size * 0.085; height: mascot.size * 0.045
                    radius: height / 2
                    x: mascot.size * (index === 0 ? 0.05 : 0.605)
                    y: mascot.size * 0.335
                    color: "#FF8FA3"
                    opacity: mascot.face === "happy" || mascot.face === "love" ? 0.7 : 0
                    Behavior on opacity { OpacityAnimator { duration: 200 } }
                }
            }
        }

        // ------------------------------------------------------------ eyes
        Item {
            id: eyes
            anchors.fill: parent

            // Gaze offset in -1..1, from lookAt or the wander timer.
            property real gx: 0
            property real gy: 0
            readonly property bool glide: !(mascot.tiny && mascot.face === "working")
            Behavior on gx { enabled: eyes.glide; SmoothedAnimation { velocity: 6 } }
            Behavior on gy { enabled: eyes.glide; SmoothedAnimation { velocity: 6 } }

            function aim() {
                if (mascot.face === "working") return
                if (mascot.lookAt) {
                    const dx = mascot.lookAt.x - mascot.width / 2, dy = mascot.lookAt.y - mascot.height * 0.45
                    const d = Math.max(1, Math.sqrt(dx * dx + dy * dy))
                    const k = Math.min(1, d / (mascot.size * 2.5))
                    gx = dx / d * k
                    gy = dy / d * k
                }
            }
            Connections { target: mascot; function onLookAtChanged() { eyes.aim() } }

            Timer {
                // Wander, or read left-to-right while working.
                running: mascot.alive && (!mascot.lookAt || mascot.face === "working" || mascot.face === "thinking")
                repeat: true
                interval: 650
                onTriggered: {
                    interval = mascot.face !== "working" ? 1800 + Math.random() * 1800 : mascot.tiny ? Ui.untilMark(650) : 1300
                    if (mascot.face === "thinking") {
                        eyes.gx = 0.6; eyes.gy = -0.7
                    } else if (mascot.face === "working") {
                        eyes.gx = eyes.gx > 0 ? -0.8 : 0.8
                        eyes.gy = 0.3
                    } else if (mascot.face === "waiting" || mascot.face === "alert") {
                        eyes.gx = 0; eyes.gy = 0.15
                    } else {
                        eyes.gx = Math.random() * 1.6 - 0.8
                        eyes.gy = Math.random() * 1.0 - 0.4
                    }
                }
            }

            Repeater {
                model: 2
                Item {
                    id: eye
                    required property int index
                    readonly property real cx: mascot.size * (index === 0 ? 0.343 : 0.657)
                    readonly property real cy: mascot.size * 0.44
                    readonly property real w: mascot.size * 0.14
                    readonly property real h: mascot.size * 0.215
                    // What this eye is drawn as.
                    readonly property string kind: {
                        const f = mascot.face
                        if (f === "wink") return index === 1 ? "arc" : "open"
                        if (f === "happy") return "arc"
                        if (f === "sleeping") return "closed"
                        if (f === "love") return "heart"
                        if (f === "dizzy") return "spiral"
                        if (f === "sad") return "sad"
                        if (f === "annoyed") return index === 0 ? "chevronRight" : "chevronLeft"
                        return "open"
                    }
                    x: cx - w / 2 + eyes.gx * mascot.size * 0.045
                    y: cy - h / 2 + eyes.gy * mascot.size * 0.035
                    width: w
                    height: h

                    // the soft light around the eye
                    Glow {
                        visible: mascot.size >= 24 && eye.kind !== "spiral"
                        anchors.centerIn: parent
                        width: eye.h * 1.7; height: width
                        tint: mascot.glow; strength: 0.4
                        transform: Scale { origin.x: eye.h * 0.85; xScale: 0.8 }
                    }

                    // open eye: a capsule of light, with a glint
                    Rectangle {
                        id: lens
                        anchors.centerIn: parent
                        visible: eye.kind === "open"
                        width: eye.w
                        height: mascot.face === "yawn" ? eye.h * 0.3
                              : mascot.face === "working" ? eye.h * 0.78
                              : eye.h
                        radius: Math.min(width, height) * (mascot.face === "yawn" ? 0.5 : 0.43)
                        scale: mascot.face === "alert" ? 1.17 : 1
                        color: mascot.ink
                        antialiasing: true
                        Behavior on height { NumberAnimation { duration: 140; easing.type: Easing.OutQuad } }
                        Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutBack } }
                        Behavior on color { ColorAnimation { duration: 200 } }
                        Rectangle {
                            visible: mascot.size >= 24 && lens.height > eye.h * 0.5
                            x: lens.width * 0.66 - width / 2; y: lens.height * 0.28 - height / 2
                            width: eye.w * 0.34; height: width; radius: width / 2
                            color: "white"
                            antialiasing: true
                        }
                    }

                    // sad eye: its top slants down on the outside
                    Shape {
                        anchors.fill: parent
                        visible: eye.kind === "sad"
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            id: tear
                            readonly property real inner: eye.h * 0.24
                            readonly property real outer: eye.h * 0.52
                            fillColor: mascot.ink; strokeColor: mascot.ink
                            strokeWidth: mascot.size * 0.02; joinStyle: ShapePath.RoundJoin
                            startX: 0; startY: eye.index === 0 ? outer : inner
                            PathLine { x: eye.w; y: eye.index === 0 ? tear.inner : tear.outer }
                            PathLine { x: eye.w; y: eye.h * 0.68 }
                            PathQuad { x: eye.w / 2; y: eye.h * 0.96; controlX: eye.w; controlY: eye.h * 0.96 }
                            PathQuad { x: 0; y: eye.h * 0.68; controlX: 0; controlY: eye.h * 0.96 }
                        }
                    }

                    // a brow, only when it says something
                    Rectangle {
                        readonly property int side: eye.index === 0 ? -1 : 1
                        visible: mascot.face === "alert" || mascot.face === "sad"
                        width: mascot.size * 0.11; height: Math.max(1.2, mascot.size * 0.026)
                        radius: height / 2
                        x: (eye.w - width) / 2
                        y: -mascot.size * (mascot.face === "alert" ? 0.068 : 0.05) - height / 2
                        rotation: side * (mascot.face === "alert" ? -8 : 18)
                        color: mascot.ink
                        opacity: 0.9
                        antialiasing: true
                    }

                    // happy eye: ∩
                    Shape {
                        anchors.centerIn: parent
                        width: eye.w * 1.5; height: eye.h * 0.7
                        visible: eye.kind === "arc"
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            fillColor: "transparent"
                            strokeColor: mascot.ink
                            strokeWidth: Math.max(1.4, mascot.size * 0.049)
                            capStyle: ShapePath.RoundCap
                            startX: 0; startY: eye.h * 0.62
                            PathQuad { x: eye.w * 1.5; y: eye.h * 0.62; controlX: eye.w * 0.75; controlY: -eye.h * 0.3 }
                        }
                    }

                    // asleep: ‿
                    Shape {
                        anchors.centerIn: parent
                        width: eye.w * 1.5; height: eye.h * 0.5
                        visible: eye.kind === "closed"
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            fillColor: "transparent"
                            strokeColor: mascot.ink
                            strokeWidth: Math.max(1.3, mascot.size * 0.04)
                            capStyle: ShapePath.RoundCap
                            startX: 0; startY: eye.h * 0.1
                            PathQuad { x: eye.w * 1.5; y: eye.h * 0.1; controlX: eye.w * 0.75; controlY: eye.h * 0.55 }
                        }
                    }

                    // annoyed: > <
                    Shape {
                        anchors.centerIn: parent
                        width: eye.w * 1.3; height: eye.h * 0.9
                        visible: eye.kind === "chevronRight" || eye.kind === "chevronLeft"
                        preferredRendererType: Shape.CurveRenderer
                        // ">" points right, "<" points left. (Named plainly: inside a
                        // path, "right" would be the item's anchor line.)
                        ShapePath {
                            fillColor: "transparent"
                            strokeColor: mascot.ink
                            strokeWidth: Math.max(1.4, mascot.size * 0.049)
                            capStyle: ShapePath.RoundCap
                            joinStyle: ShapePath.RoundJoin
                            startX: eye.w * 1.3 * (eye.kind === "chevronRight" ? 0.15 : 0.85); startY: eye.h * 0.9 * 0.15
                            PathLine { x: eye.w * 1.3 * (eye.kind === "chevronRight" ? 0.85 : 0.15); y: eye.h * 0.9 * 0.5 }
                            PathLine { x: eye.w * 1.3 * (eye.kind === "chevronRight" ? 0.15 : 0.85); y: eye.h * 0.9 * 0.85 }
                        }
                    }

                    // in love: a heart of light, beating
                    Shape {
                        id: heart
                        readonly property real base: eye.w * 1.7 / 24
                        anchors.centerIn: parent
                        width: 24; height: 24
                        visible: eye.kind === "heart"
                        scale: base
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            fillColor: mascot.ink
                            strokeColor: "transparent"
                            PathSvg { path: "M12 21l-1.5 -1.4c-5.2 -4.7 -8.5 -7.7 -8.5 -11.4c0 -3 2.4 -5.2 5.4 -5.2c1.7 0 3.4 0.8 4.6 2.1c1.2 -1.3 2.9 -2.1 4.6 -2.1c3 0 5.4 2.2 5.4 5.2c0 3.7 -3.3 6.7 -8.5 11.4z" }
                        }
                        SequentialAnimation on scale {
                            running: mascot.face === "love" && mascot.alive
                            loops: Animation.Infinite
                            NumberAnimation { to: heart.base * 1.15; duration: 260; easing.type: Easing.OutQuad }
                            NumberAnimation { to: heart.base; duration: 340; easing.type: Easing.InQuad }
                        }
                    }

                    // dizzy eye: a spinning spiral
                    Item {
                        anchors.centerIn: parent
                        width: eye.w * 1.7; height: width
                        visible: eye.kind === "spiral"
                        Shape {
                            anchors.fill: parent
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                fillColor: "transparent"
                                strokeColor: mascot.ink
                                strokeWidth: Math.max(1.2, mascot.size * 0.03)
                                capStyle: ShapePath.RoundCap
                                PathPolyline {
                                    path: {
                                        const pts = [], c = eye.w * 0.85, turns = 2.2
                                        for (let i = 0; i <= 44; i++) {
                                            const t = i / 44, a = t * turns * 2 * Math.PI, r = t * c * 0.95
                                            pts.push(Qt.point(c + r * Math.cos(a), c + r * Math.sin(a)))
                                        }
                                        return pts
                                    }
                                }
                            }
                        }
                        RotationAnimator on rotation {
                            running: mascot.alive && mascot.face === "dizzy"
                            from: eye.index === 0 ? 0 : 360; to: eye.index === 0 ? 360 : 0
                            duration: 700; loops: Animation.Infinite
                        }
                    }
                }
            }

            // blink: squash the eyes vertically, on the render thread
            transform: Scale {
                id: blinkScale
                origin.y: mascot.size * 0.455
                yScale: 1
            }
            SequentialAnimation {
                id: blink
                NumberAnimation { target: blinkScale; property: "yScale"; to: 0.1; duration: 70 }
                NumberAnimation { target: blinkScale; property: "yScale"; to: 1; duration: 110 }
            }
            Timer {
                running: (mascot.alive || mascot.blinks) && ["happy", "dizzy", "sleeping", "love", "wink", "annoyed"].indexOf(mascot.face) < 0
                repeat: true
                interval: 2600 + Math.random() * 2600
                onTriggered: {
                    interval = 2200 + Math.random() * 3200
                    if (mascot.tiny) { blinkScale.yScale = 0.1; lids.restart() } else blink.restart()
                }
            }
            // The small Nilo just shuts its eyes and opens them: two frames, not a dozen.
            Timer { id: lids; interval: 120; onTriggered: blinkScale.yScale = 1 }
        }

        // ------------------------------------------------------------ mouth
        Item {
            id: mouth
            readonly property real cx: mascot.size * 0.5
            readonly property real cy: mascot.size * 0.602
            x: cx - width / 2
            y: cy - height / 2
            width: mascot.size * 0.18
            height: mascot.size * 0.08

            // a short line of light
            Rectangle {
                anchors.centerIn: parent
                visible: ["happy", "sad", "alert", "dizzy", "love", "wink", "yawn", "thinking"].indexOf(mascot.face) < 0
                width: mascot.face === "working" || mascot.face === "sleeping" ? mascot.size * 0.06 : mascot.size * 0.09
                height: Math.max(1.2, mascot.size * 0.028)
                radius: height / 2
                color: mascot.ink
                opacity: 0.85
                Behavior on width { NumberAnimation { duration: 160 } }
            }
            // surprised / dizzy: a small ring; a yawn: a big one
            Rectangle {
                anchors.centerIn: parent
                visible: mascot.face === "alert" || mascot.face === "dizzy" || mascot.face === "yawn"
                width: mascot.size * (mascot.face === "yawn" ? 0.12 : 0.075); height: width * (mascot.face === "yawn" ? 1.15 : 1)
                radius: width / 2
                color: "transparent"
                border.width: Math.max(1.2, mascot.size * 0.024)
                border.color: mascot.ink
            }
            // thinking: three dots, one after the other
            Row {
                anchors.centerIn: parent
                visible: mascot.face === "thinking"
                spacing: mascot.size * 0.025
                Repeater {
                    model: 3
                    Rectangle {
                        id: dot
                        required property int index
                        width: Math.max(1.6, mascot.size * 0.03); height: width; radius: width / 2
                        color: mascot.ink
                        opacity: 0.35
                        SequentialAnimation on opacity {
                            running: mascot.alive && mascot.face === "thinking"
                            loops: Animation.Infinite
                            PauseAnimation { duration: dot.index * 180 }
                            NumberAnimation { to: 1; duration: 220 }
                            NumberAnimation { to: 0.35; duration: 380 }
                            PauseAnimation { duration: (2 - dot.index) * 180 }
                        }
                    }
                }
            }
            // smile or frown
            Shape {
                anchors.fill: parent
                visible: ["happy", "sad", "love", "wink"].indexOf(mascot.face) >= 0
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: mascot.ink
                    strokeWidth: Math.max(1.3, mascot.size * 0.032)
                    capStyle: ShapePath.RoundCap
                    readonly property bool smile: mascot.face !== "sad"
                    startX: mouth.width * (smile ? 0.1 : 0.28)
                    startY: mouth.height * (smile ? 0.25 : 0.8)
                    PathQuad {
                        x: mouth.width * (mascot.face !== "sad" ? 0.9 : 0.72)
                        y: mouth.height * (mascot.face !== "sad" ? 0.25 : 0.8)
                        controlX: mouth.width * 0.5
                        controlY: mouth.height * (mascot.face !== "sad" ? 1.15 : 0.05)
                    }
                }
            }
        }

        // asleep: a few z's drift up, then stay (no endless loop while resting)
        Item {
            id: zz
            z: 6
            visible: mascot.face === "sleeping"
            x: mascot.size * 0.78; y: -mascot.size * 0.1
            Repeater {
                model: 3
                Text {
                    required property int index
                    x: index * mascot.size * 0.12
                    y: -index * mascot.size * 0.16
                    text: "z"
                    color: "#C9D6EE"
                    font.pixelSize: Math.max(7, mascot.size * (0.16 + index * 0.05))
                    font.weight: Font.Bold
                    opacity: 0.85 - index * 0.2
                }
            }
            SequentialAnimation on y {
                running: zz.visible
                loops: 4
                NumberAnimation { from: -mascot.size * 0.02; to: -mascot.size * 0.14; duration: 1400; easing.type: Easing.InOutSine }
                NumberAnimation { to: -mascot.size * 0.02; duration: 1400; easing.type: Easing.InOutSine }
            }
        }

        // in love: two hearts float up and fade
        Repeater {
            model: 2
            Text {
                id: floatHeart
                required property int index
                z: 6
                text: "♥"
                color: "#FF7AA8"
                font.pixelSize: Math.max(8, mascot.size * 0.22)
                x: mascot.size * (index === 0 ? 0.12 : 0.74)
                y: 0
                opacity: 0
                Connections { target: mascot; function onPetted() { floatUp.restart() } }
                ParallelAnimation {
                    id: floatUp
                    NumberAnimation { target: floatHeart; property: "y"; from: mascot.size * 0.15; to: -mascot.size * 0.35; duration: 1200 + floatHeart.index * 200; easing.type: Easing.OutQuad }
                    SequentialAnimation {
                        NumberAnimation { target: floatHeart; property: "opacity"; to: 0.95; duration: 150 }
                        PauseAnimation { duration: 600 }
                        NumberAnimation { target: floatHeart; property: "opacity"; to: 0; duration: 500 }
                    }
                }
            }
        }

        // what is worn on top
        Outfit { z: 5; s: mascot.size; name: mascot.outfit }
        Outfit { z: 5; s: mascot.size; name: mascot.head; half: "head" }

        // ------------------------------------------------------------ motion
        // breathing
        scale: 1 + 0.035 * breath.value
        Pulse {
            id: breath
            running: mascot.alive && !mascot.tiny && mascot.face !== "dizzy" && !Ui.reduceMotion
        }
        // dizzy wobble
        SequentialAnimation on rotation {
            running: mascot.alive && mascot.face === "dizzy"
            loops: Animation.Infinite
            NumberAnimation { to: 9; duration: 180; easing.type: Easing.InOutSine }
            NumberAnimation { to: -9; duration: 360; easing.type: Easing.InOutSine }
            NumberAnimation { to: 0; duration: 180; easing.type: Easing.InOutSine }
        }
    }

    // hops: happy jump and alert bounce
    transform: [
        Translate { id: hop; y: 0 },
        Scale { id: squashScale; origin.x: mascot.width / 2; origin.y: mascot.height; xScale: 1; yScale: 1 },
        // dancing: a step, a lean from the feet, a nod
        Translate { id: groove; x: 0; y: 0 },
        Rotation { id: swayTurn; origin.x: mascot.width / 2; origin.y: mascot.height; angle: 0 },
        Scale { id: beatScale; origin.x: mascot.width / 2; origin.y: mascot.height; xScale: 1; yScale: 1 }
    ]
    readonly property bool hopping: alive && (face === "happy" || face === "alert")
    onHoppingChanged: if (hopping) hops.restart(); else { hops.stop(); hop.y = 0 }
    // A request may wait for hours: two hops now and then, not hopping all along.
    Timer {
        running: mascot.hopping && mascot.face === "alert"
        triggeredOnStart: true
        interval: 8000
        repeat: true
        onTriggered: hops.restart()
    }
    SequentialAnimation {
        id: hops
        loops: 2
        NumberAnimation { target: hop; property: "y"; to: -mascot.size * (mascot.face === "alert" ? 0.12 : 0.25); duration: 170; easing.type: Easing.OutQuad }
        NumberAnimation { target: hop; property: "y"; to: 0; duration: 220; easing.type: Easing.OutBounce }
        PauseAnimation { duration: 120 }
    }
    SequentialAnimation {
        id: squash
        ParallelAnimation {
            NumberAnimation { target: squashScale; property: "xScale"; to: 1.18; duration: 80 }
            NumberAnimation { target: squashScale; property: "yScale"; to: 0.8; duration: 80 }
        }
        ParallelAnimation {
            SpringAnimation { target: squashScale; property: "xScale"; to: 1; spring: 5; damping: 0.18; epsilon: 0.005 }
            SpringAnimation { target: squashScale; property: "yScale"; to: 1; spring: 5; damping: 0.18; epsilon: 0.005 }
        }
    }

    SequentialAnimation {
        id: spin
        ParallelAnimation {
            NumberAnimation { target: holder; property: "rotation"; from: 0; to: 360; duration: 620; easing.type: Easing.OutBack }
            SequentialAnimation {
                NumberAnimation { target: hop; property: "y"; to: -mascot.size * 0.35; duration: 220; easing.type: Easing.OutQuad }
                NumberAnimation { target: hop; property: "y"; to: 0; duration: 380; easing.type: Easing.OutBounce }
            }
        }
        PropertyAction { target: holder; property: "rotation"; value: 0 }
    }

    Rectangle {
        id: badgeDot
        width: Math.max(9, mascot.size * 0.42)
        height: width
        radius: width / 2
        x: mascot.width - width * 0.7
        y: -height * 0.25
        gradient: Gradient {
            GradientStop { position: 0; color: "#FFD978" }
            GradientStop { position: 1; color: "#F2A93B" }
        }
        border.color: "#0A0A0C"
        border.width: 1.5
        scale: mascot.badge ? 1 : 0
        visible: scale > 0
        Behavior on scale { NumberAnimation { duration: 260; easing.type: Easing.OutBack } }
        Text {
            anchors.centerIn: parent
            text: "!"
            color: "#0A0A0C"
            font.pixelSize: parent.width * 0.75
            font.weight: Font.Black
        }
    }

    // petting: rest the pointer on Nilo for a moment
    HoverHandler { id: petHover; enabled: mascot.pettable }
    Timer {
        running: petHover.hovered && mascot.pettable && !dizzyTimer.running && mascot.expression === ""
        interval: 1400
        onTriggered: { mascot.express("love", 2000); mascot.petted() }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: (mouse) => mouse.button === Qt.RightButton ? mascot.wardrobeRequested() : mascot.poke()
    }
}
