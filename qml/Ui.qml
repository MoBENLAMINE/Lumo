pragma Singleton
import QtQuick
import "Themes.js" as Themes

QtObject {
    id: ui

    // The theme, resolved (Themes.js): the island sets it from Looks; the
    // preview in Settings → Themes has a Ui of its own.
    property var look: Themes.resolve({ base: "classic" }, true)
    readonly property bool light: !look.dark
    // Arabic reads right to left: the windows mirror their layout with it (main.cpp sets the direction).
    readonly property bool rtl: (typeof shell !== "undefined" && shell.language.substring(0, 2) === "ar")
                                || (typeof shell !== "undefined" && shell.language === "" && Qt.locale().textDirection === Qt.RightToLeft)
    readonly property bool contrast: typeof options !== "undefined" && options.highContrast === true
    function alpha(c, a) { const k = Qt.lighter(c, 1.0); return Qt.rgba(k.r, k.g, k.b, a) }
    function mix(a, b, k) { const x = Qt.lighter(a, 1.0), y = Qt.lighter(b, 1.0); return Qt.rgba(x.r + (y.r - x.r) * k, x.g + (y.g - x.g) * k, x.b + (y.b - x.b) * k, x.a + (y.a - x.a) * k) }
    // The island shows liquid glass (Windows): its own tint stays light.
    property bool liquid: false
    readonly property bool seeThrough: look.seeThrough
    readonly property real _a: seeThrough && liquid ? look.opacity * (light ? 0.75 : 0.6) : look.opacity

    readonly property color ground: look.bg             // the island's color, never see-through
    readonly property color island: alpha(look.bg, _a)
    // the island and Settings get a little depth toward the bottom
    readonly property color islandLow: alpha(look.bg2, _a)
    readonly property color card: look.card
    readonly property color control: look.control       // buttons, fields, a card under the pointer
    readonly property color cardHover: control
    readonly property color controlHover: mix(control, text, 0.1)
    readonly property color line: contrast ? mix(look.line, look.text, 0.4) : look.line
    readonly property color text: contrast ? (light ? "#000000" : "#FFFFFF") : look.text
    readonly property color dim: contrast ? mix(look.dim, look.text, 0.55) : look.dim
    readonly property color faint: mix(dim, look.bg, contrast ? 0.1 : 0.3)
    // menus and tips: over everything, never see-through
    readonly property color panel: Themes.over(String(look.control), String(look.bg))
    readonly property color track: mix(look.line, look.text, 0.12)
    // code and fields: a step into the card
    readonly property color well: mix(Themes.over(String(look.card), String(look.bg)), light ? "#FFFFFF" : "#000000", 0.3)
    // The theme's accent, or the one you chose (KDE's or Windows', the
    // wallpaper's, the album's, your own): the island sets it.
    property color accent: look.accent
    readonly property color accentInk: Themes.onColor(hex(accent))
    // Reduce motion: loops calm down, flourishes are skipped (Prefs, or a still theme).
    property bool reduceMotion: false
    // the light Nilo's face is drawn with
    readonly property color glow: "#8FE3FF"
    readonly property color good: look.good
    readonly property color bad: look.bad
    readonly property color warn: look.warn
    readonly property color info: look.info
    readonly property color shell: look.shell
    readonly property color shellInk: Themes.onColor(String(look.shell))
    // added and removed lines
    readonly property color added: alpha(good, light ? 0.14 : 0.18)
    readonly property color removed: alpha(bad, light ? 0.13 : 0.18)
    function soft(c, a) { return alpha(c, a === undefined ? 0.16 : a) }
    function ink(c) { return Themes.onColor(hex(c)) }   // text on this color
    function hex(c) { const k = Qt.lighter(c, 1.0); return Themes.hex(k.r * 255, k.g * 255, k.b * 255) }
    // A color as text or an icon on a card: darker or lighter until it reads.
    function readable(c) { return Themes.readable(hex(c), Themes.over(String(look.card), String(look.bg)), 3) }

    function readableOn(c, on) { return Themes.readable(hex(c), hex(on), 3) }

    // ---- shapes
    // A card's corner, from what it is in the plain theme (14 for a big card).
    function r(n) { return Math.round(n * look.radius / 14) }
    // A button's corner, for its height.
    function rc(h) { return look.buttons === "round" ? h / 2 : look.buttons === "soft" ? Math.min(h / 2, Math.max(4, Math.min(10, look.radius * 0.8))) : Math.min(3, look.radius) }
    readonly property int edgeWidth: look.outline
    readonly property color edge: look.outline > 0 ? line : "transparent"
    readonly property int gap: look.gap
    // ---- the island's frame. A panel floats under the screen's edge; the others hang from it.
    readonly property bool floating: look.frame === "panel"
    readonly property int lift: floating ? 8 : 0
    readonly property real openRadius: look.frame === "mosaic" ? 0 : look.frameRadius
    readonly property real pillRadius: look.frame === "notch" ? compactHeight / 2 : look.frame === "panel" ? Math.min(compactHeight / 2, look.frameRadius) : 4
    // what the open frame keeps around its content: the console's plastic and buttons
    readonly property var inset: look.frame === "console" ? { side: 26, top: 20, bottom: 88 } : look.frame === "mosaic" ? { side: 0, top: 0, bottom: 6 } : { side: 0, top: 0, bottom: 0 }
    // where the pages' names go: above the page, below it or along its left side
    readonly property string navPlace: look.nav === "words" || look.nav === "dock" ? "bottom" : look.nav === "side" ? "side" : "top"

    // The card of a session in this state, for the themes that color it.
    function tone(status) {
        if (!look.toned) return card
        return look.tones[status === "working" ? 0 : status === "done" ? 1 : status === "waiting" ? 2 : status === "error" ? 3 : 4]
    }

    // ---- motion: how the island springs to its size
    readonly property real spring: look.motion === "calm" ? 2.2 : look.motion === "bouncy" ? 4.2 : 3.2
    readonly property real damping: look.motion === "calm" ? 0.46 : look.motion === "bouncy" ? 0.22 : 0.31

    // ---- text
    readonly property string systemFont: typeof looks !== "undefined" ? looks.systemFont : Qt.application.font.family
    readonly property string font: look.font || systemFont
    // In capitals, which name the same font: Looks::useFont changes every text
    // that wears `font`, and must know those that ask for these.
    readonly property string headFont: (look.headFont || font).toUpperCase()
    // Windows has no "monospace" family: it would fall back to the interface font.
    readonly property string mono: look.mono ? look.mono.toUpperCase() : Qt.platform.os === "windows" ? "Cascadia Mono" : "monospace"
    readonly property real textScale: look.textScale * (typeof options !== "undefined" && options.textScale > 0 ? options.textScale : 1)
    function px(n) { return Math.max(8, Math.round(n * textScale)) }
    readonly property int small: px(11)
    readonly property int body: px(13)
    readonly property int title: px(15)

    // Nilo's icons: 24×24 stroke paths for Icon.qml, so every button speaks the
    // same visual language whatever emoji font the desktop has.
    readonly property var icons: ({
        eye: "M2 12s3.5 -7 10 -7s10 7 10 7s-3.5 7 -10 7s-10 -7 -10 -7z M9 12a3 3 0 1 0 6 0a3 3 0 1 0 -6 0",
        eyeOff: "M3 3l18 18 M10.6 5.1a10 10 0 0 1 1.4 -0.1c6.5 0 10 7 10 7a17 17 0 0 1 -3.2 4.2 M6.6 6.6c-2.7 1.8 -4.6 5.4 -4.6 5.4s3.5 7 10 7a9.7 9.7 0 0 0 5.4 -1.6 M9.9 9.9a3 3 0 0 0 4.2 4.2",
        mic: "M12 4a3 3 0 0 0 -3 3v5a3 3 0 0 0 6 0v-5a3 3 0 0 0 -3 -3z M6 11a6 6 0 0 0 12 0 M12 17v3 M9 20h6",
        volume: "M4 9h4l5 -4v14l-5 -4h-4z M16.5 8.5a5 5 0 0 1 0 7 M19 6a8.5 8.5 0 0 1 0 12",
        volumeOff: "M4 9h4l5 -4v14l-5 -4h-4z M17 9.5l5 5 M22 9.5l-5 5",
        gear: "M5.5 12a6.5 6.5 0 1 0 13 0a6.5 6.5 0 1 0 -13 0 M9.5 12a2.5 2.5 0 1 0 5 0a2.5 2.5 0 1 0 -5 0 M12 3v2.5 M12 18.5v2.5 M3 12h2.5 M18.5 12h2.5 M5.6 5.6l1.8 1.8 M16.6 16.6l1.8 1.8 M5.6 18.4l1.8 -1.8 M16.6 7.4l1.8 -1.8",
        jump: "M7 17l10 -10 M9 7h8v8",
        close: "M6 6l12 12 M18 6l-12 12",
        chevronDown: "M6 9l6 6l6 -6",
        chevronUp: "M6 15l6 -6l6 6",
        chevronRight: "M9 6l6 6l-6 6",
        send: "M12 19v-14 M6 11l6 -6l6 6",
        stop: "M7 7h10v10h-10z",
        paperclip: "M20 11.5l-8.2 8.2a5 5 0 0 1 -7.1 -7.1l8.5 -8.5a3.3 3.3 0 0 1 4.7 4.7l-8.5 8.5a1.7 1.7 0 0 1 -2.4 -2.4l7.8 -7.8",
        pencil: "M4 20h4l11 -11l-4 -4l-11 11z M13.5 6.5l4 4",
        check: "M5 12.5l4.5 4.5l9.5 -10",
        play: "M8 5.5v13l10.5 -6.5z",
        pause: "M8 5v14 M16 5v14",
        skipBack: "M18 6v12l-9 -6z M6 6v12",
        skipForward: "M6 6v12l9 -6z M18 6v12",
        search: "M4 11a7 7 0 1 0 14 0a7 7 0 1 0 -14 0 M21 21l-5 -5",
        shuffle: "M16 4h4v4 M4 20l16 -16 M20 16v4h-4 M15 15l5 5 M4 4l5 5",
        repeat: "M17 2l3 3l-3 3 M4 11v-2a4 4 0 0 1 4 -4h12 M7 22l-3 -3l3 -3 M20 13v2a4 4 0 0 1 -4 4h-12",
        music: "M9 18v-12l11 -2v12 M3 18a3 3 0 1 0 6 0a3 3 0 1 0 -6 0 M14 16a3 3 0 1 0 6 0a3 3 0 1 0 -6 0",
        terminal: "M5 7l5 5l-5 5 M12 17h7",
        shield: "M12 3l8 3v6c0 4.5 -3.4 8.2 -8 9c-4.6 -0.8 -8 -4.5 -8 -9v-6z M9 12l2 2l4 -4",
        question: "M3 12a9 9 0 1 0 18 0a9 9 0 1 0 -18 0 M9.5 9.5a2.5 2.5 0 1 1 3.5 2.3c-0.7 0.3 -1 0.9 -1 1.7v0.5 M12 17.5v0.01",
        plan: "M9 6h11 M9 12h11 M9 18h11 M4.5 6h0.01 M4.5 12h0.01 M4.5 18h0.01",
        sliders: "M4 8h9 M17 8h3 M4 16h3 M11 16h9 M13 8a2 2 0 1 0 4 0a2 2 0 1 0 -4 0 M7 16a2 2 0 1 0 4 0a2 2 0 1 0 -4 0",
        chat: "M6 5h12a2 2 0 0 1 2 2v8a2 2 0 0 1 -2 2h-7l-4 3v-3h-1a2 2 0 0 1 -2 -2v-8a2 2 0 0 1 2 -2z",
        info: "M3 12a9 9 0 1 0 18 0a9 9 0 1 0 -18 0 M12 11v5 M12 8v0.01",
        // the island's pages
        agents: "M7 8h10a3 3 0 0 1 3 3v5a3 3 0 0 1 -3 3h-10a3 3 0 0 1 -3 -3v-5a3 3 0 0 1 3 -3z M9 13v1 M15 13v1 M12 5v3 M8 19v2 M16 19v2",
        today: "M4 7a2 2 0 0 1 2 -2h12a2 2 0 0 1 2 2v12a2 2 0 0 1 -2 2h-12a2 2 0 0 1 -2 -2z M4 10h16 M8 3v4 M16 3v4 M8 14h3v3h-3z",
        system: "M4 19h16 M6 16v-5 M10 16v-9 M14 16v-6 M18 16v-11",
        tools: "M14.5 5.5a4 4 0 0 0 -5 5l-5.5 5.5a1.8 1.8 0 0 0 2.5 2.5l5.5 -5.5a4 4 0 0 0 5 -5l-2.5 2.5l-2.5 -0.5l-0.5 -2.5z",
        // controls
        wifi: "M2.5 9a14 14 0 0 1 19 0 M5.5 12.5a9.5 9.5 0 0 1 13 0 M8.5 16a5 5 0 0 1 7 0 M12 19.5v0.01",
        wifiOff: "M3 3l18 18 M8.5 16a5 5 0 0 1 7 0 M5.5 12.5a9.5 9.5 0 0 1 4 -2.3 M2.5 9a14 14 0 0 1 4.3 -2.6 M14 10.3a9.5 9.5 0 0 1 4.5 2.2 M12 19.5v0.01",
        bluetooth: "M7 7l10 10l-5 4v-18l5 4l-10 10",
        micOff: "M3 3l18 18 M9 9v3a3 3 0 0 0 5.1 2.1 M15 10.3v-3.3a3 3 0 0 0 -5.7 -1.3 M6 11a6 6 0 0 0 9.9 4.6 M18 11a6 6 0 0 1 -0.3 1.9 M12 17v3 M9 20h6",
        sun: "M8 12a4 4 0 1 0 8 0a4 4 0 1 0 -8 0 M12 2v2 M12 20v2 M4.9 4.9l1.4 1.4 M17.7 17.7l1.4 1.4 M2 12h2 M20 12h2 M4.9 19.1l1.4 -1.4 M17.7 6.3l1.4 -1.4",
        moon: "M20 14.5a8 8 0 1 1 -10.5 -10.5a6.5 6.5 0 0 0 10.5 10.5z",
        battery: "M3 8a2 2 0 0 1 2 -2h12a2 2 0 0 1 2 2v8a2 2 0 0 1 -2 2h-12a2 2 0 0 1 -2 -2z M22 10.5v3",
        bolt: "M13 3l-8 11h6l-1 7l8 -11h-6z",
        leaf: "M5 19c0 -8 5 -14 15 -14c0 10 -6 15 -14 15 M5 19c3 -4 6 -7 10 -9",
        gauge: "M4 17a8 8 0 1 1 16 0 M12 17l4 -5 M12 17v0.01",
        coffee: "M5 9h11v5a5 5 0 0 1 -5 5h-1a5 5 0 0 1 -5 -5z M16 10h1.5a2.5 2.5 0 0 1 0 5h-1.5 M8 3v3 M12 3v3",
        bell: "M6 16v-5a6 6 0 0 1 12 0v5l2 2h-16z M10 20.5a2 2 0 0 0 4 0",
        bellOff: "M3 3l18 18 M8.3 5.6a6 6 0 0 1 9.7 5.4v5l2 2h-14l2 -2v-5 M10 20.5a2 2 0 0 0 4 0",
        output: "M4 9h4l5 -4v14l-5 -4h-4z M17 9.5a3.5 3.5 0 0 1 0 5",
        // system
        cpu: "M7 7h10v10h-10z M10 10h4v4h-4z M9 3v4 M15 3v4 M9 17v4 M15 17v4 M3 9h4 M3 15h4 M17 9h4 M17 15h4",
        memory: "M3 8h18v8h-18z M7 8v8 M11 8v8 M15 8v8 M5 16v3 M19 16v3",
        down: "M12 4v14 M6 12l6 6l6 -6",
        up: "M12 20v-14 M6 12l6 -6l6 6",
        globe: "M3 12a9 9 0 1 0 18 0a9 9 0 1 0 -18 0 M3 12h18 M12 3a14 14 0 0 1 0 18 M12 3a14 14 0 0 0 0 18",
        // tools
        power: "M12 3v9 M6.3 6.3a8 8 0 1 0 11.4 0",
        lock: "M6 11h12v9h-12z M8.5 11v-3a3.5 3.5 0 0 1 7 0v3",
        logout: "M14 4h4a2 2 0 0 1 2 2v12a2 2 0 0 1 -2 2h-4 M10 16l-4 -4l4 -4 M6 12h10",
        restart: "M4 12a8 8 0 1 0 2.3 -5.7 M4 4v4h4",
        timer: "M5 13a7 7 0 1 0 14 0a7 7 0 1 0 -14 0 M12 13v-3.5 M10 3h4 M12 3v3",
        stopwatch: "M5 13a7 7 0 1 0 14 0a7 7 0 1 0 -14 0 M12 13l3 -3 M10 3h4 M17.5 6.5l1.5 -1.5",
        focus: "M4 12a8 8 0 1 0 16 0a8 8 0 1 0 -16 0 M8 12a4 4 0 1 0 8 0a4 4 0 1 0 -8 0 M12 12v0.01",
        picker: "M15 4l5 5 M13.5 5.5l5 5l-9 9h-5v-5z M8 12l4 4",
        camera: "M4 8h3l2 -3h6l2 3h3a1 1 0 0 1 1 1v9a1 1 0 0 1 -1 1h-16a1 1 0 0 1 -1 -1v-9a1 1 0 0 1 1 -1z M9 13a3 3 0 1 0 6 0a3 3 0 1 0 -6 0",
        shelf: "M4 13l2.5 -7h11l2.5 7 M4 13v5a1 1 0 0 0 1 1h14a1 1 0 0 0 1 -1v-5 M4 13h4.5a3.5 3.5 0 0 0 7 0h4.5",
        file: "M7 3h7l5 5v12a1 1 0 0 1 -1 1h-11a1 1 0 0 1 -1 -1v-16a1 1 0 0 1 1 -1z M14 3v5h5",
        folder: "M3 7a2 2 0 0 1 2 -2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1 -2 2h-14a2 2 0 0 1 -2 -2z",
        note: "M6 4h12v16h-12z M9 9h6 M9 13h6 M9 17h3",
        copy: "M9 9h11v11h-11z M5 15h-1v-11h11v1",
        plus: "M12 5v14 M5 12h14",
        minus: "M5 12h14",
        trash: "M4 7h16 M9 7v-3h6v3 M6 7l1 13h10l1 -13",
        flag: "M5 21v-17 M5 4h11l-2 4l2 4h-11",
        // weather
        cloud: "M7 18a4.5 4.5 0 0 1 -0.5 -9a6 6 0 0 1 11.5 1.5a4 4 0 0 1 0 7.5z",
        cloudSun: "M8 4v1.5 M3.5 9h1.5 M4.8 5.8l1 1 M11.2 5.8l-1 1 M6 11a3 3 0 1 1 5 -2.2 M9 19a4 4 0 0 1 -0.3 -8a5 5 0 0 1 9.6 1.4a3.4 3.4 0 0 1 0 6.6z",
        fog: "M4 9h16 M6 13h12 M4 17h16",
        rain: "M7 14a4.5 4.5 0 0 1 -0.5 -9a6 6 0 0 1 11.5 1.5a4 4 0 0 1 0 7.5 M8 17l-1 3 M12 17l-1 3 M16 17l-1 3",
        snow: "M7 14a4.5 4.5 0 0 1 -0.5 -9a6 6 0 0 1 11.5 1.5a4 4 0 0 1 0 7.5 M8 18v0.01 M12 18v0.01 M16 18v0.01 M10 21v0.01 M14 21v0.01",
        storm: "M7 14a4.5 4.5 0 0 1 -0.5 -9a6 6 0 0 1 11.5 1.5a4 4 0 0 1 0 7.5 M13 13l-2.5 4h3l-2.5 4",
        // music
        expand: "M4 9v-5h5 M20 9v-5h-5 M4 15v5h5 M20 15v5h-5",
        lyrics: "M5 6h14 M5 10h10 M5 14h14 M5 18h7",
        mixer: "M6 4v16 M12 4v16 M18 4v16 M4 14h4 M10 8h4 M16 16h4",
        // agents, follow-up and the rest
        warning: "M12 4l9 16h-18z M12 10v4 M12 17v0.01",
        history: "M4 12a8 8 0 1 0 2.3 -5.7 M4 4v4h4 M12 8v4l3 2",
        branch: "M7 5v10 M5 5a2 2 0 1 0 4 0a2 2 0 1 0 -4 0 M5 17a2 2 0 1 0 4 0a2 2 0 1 0 -4 0 M15 7a2 2 0 1 0 4 0a2 2 0 1 0 -4 0 M17 9c0 4 -10 2 -10 6",
        chart: "M4 20h16 M7 20v-6 M12 20v-12 M17 20v-9",
        server: "M4 5h16v6h-16z M4 13h16v6h-16z M8 8v0.01 M8 16v0.01",
        scan: "M4 8v-4h4 M16 4h4v4 M20 16v4h-4 M8 20h-4v-4 M8 10h8 M8 14h5",
        link: "M10 14a4 4 0 0 0 6 0l3 -3a4 4 0 0 0 -6 -6l-1 1 M14 10a4 4 0 0 0 -6 0l-3 3a4 4 0 0 0 6 6l1 -1",
        spark: "M12 3l2 7l7 2l-7 2l-2 7l-2 -7l-7 -2l7 -2z"
    })

    // Island geometry.
    readonly property int compactHeight: look.pillHeight
    readonly property int openWidth: look.islandWidth
    readonly property int maxOpenHeight: 560

    // Nilo's wardrobe, in two halves. "auto" puts the headphones on while music
    // plays. The same id in both lists makes a whole costume. `needs`: earned,
    // after that many finished sessions.
    readonly property var heads: [
        { id: "auto", label: qsTr("Auto") }, { id: "", label: qsTr("None") },
        { id: "ninja", label: qsTr("Ninja") }, { id: "pirate", label: qsTr("Pirate") }, { id: "duelist", label: qsTr("Swordsman") },
        { id: "samurai", label: qsTr("Samurai") }, { id: "boxer", label: qsTr("Fighter") }, { id: "jellaba", label: qsTr("Jellaba hood") },
        { id: "tarbouche", label: qsTr("Tarbouche") }, { id: "crown", label: qsTr("Crown") },
        { id: "lion", label: qsTr("Lion") }, { id: "student", label: qsTr("Eng. student") },
        { id: "engineer", label: qsTr("Engineer") }, { id: "military", label: qsTr("Officer's cap") },
        { id: "headphones", label: qsTr("Headphones") }, { id: "sunglasses", label: qsTr("Sunglasses") },
        { id: "wizard", label: qsTr("Wizard"), needs: 50 }, { id: "astronaut", label: qsTr("Astronaut"), needs: 150 }
    ]
    readonly property var outfits: [
        { id: "", label: qsTr("None") },
        { id: "ninja", label: qsTr("Ninja") }, { id: "pirate", label: qsTr("Pirate") }, { id: "duelist", label: qsTr("Swordsman") },
        { id: "samurai", label: qsTr("Samurai") }, { id: "boxer", label: qsTr("Fighter") }, { id: "jellaba", label: qsTr("White jellaba") },
        { id: "military", label: qsTr("Dress uniform") },
        { id: "medal", label: qsTr("Medal"), needs: 10 }, { id: "astronaut", label: qsTr("Space pack"), needs: 150 }
    ]

    // A choice as it stands today: one from an older Nilo (a witch hat, a
    // beanie…) is no longer in the wardrobe and acts as "auto", or as nothing.
    function headChoice(choice) { return heads.some(o => o.id === choice) ? choice : "auto" }
    function outfitChoice(choice) { return outfits.some(o => o.id === choice) ? choice : "" }

    // What Nilo actually wears for a choice ("" for nothing).
    function headFor(choice, musicPlaying) {
        const c = headChoice(choice)
        return c === "auto" ? (musicPlaying ? "headphones" : "") : c
    }

    // The head of a project's own look; one from before the wardrobe had two
    // halves only says `outfit`.
    function projectHead(look) {
        const c = look.head !== undefined ? look.head : look.outfit || ""
        return heads.some(o => o.id === c) && c !== "auto" ? c : ""
    }

    function statusColor(status) {
        switch (status) {
        case "working": return info
        case "waiting": return warn
        case "done": return good
        case "error": return bad
        default: return dim
        }
    }

    // Nilo's color for an agent's: Claude's own terracotta becomes the theme's
    // Nilo color, or your accent; the other agents keep theirs.
    readonly property color nilo: look.niloColor || accent
    function niloColor(agentColor) {
        return Qt.colorEqual(agentColor, "#D97757") ? nilo : agentColor
    }

    // The locale's short time, never with seconds ("14:05", "2:05 PM").
    function timeFormat() {
        return Qt.locale().timeFormat(Locale.ShortFormat).replace(/[:.]ss/, "").replace(/ t$/, "").trim()
    }

    function ago(ms) {
        const s = Math.max(0, Math.round((Date.now() - ms) / 1000))
        if (s < 5) return qsTr("now")
        if (s < 60) return qsTr("%1 s").arg(s)
        if (s < 3600) return qsTr("%1 min").arg(Math.round(s / 60))
        return qsTr("%1 h").arg(Math.round(s / 3600))
    }

    // Milliseconds until the clock's next multiple of `step`: what ticks on the
    // same marks is drawn in one frame.
    function untilMark(step) {
        const left = step - Date.now() % step
        return left < step / 4 ? left + step : left
    }
}
