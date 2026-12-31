.pragma library
// Nilo's themes. A theme is a flat list of choices (a "spec"): its colors, its
// shapes, its fonts, its backdrop, how the island moves… Every theme comes in
// dark and in light: `colors` below hold what the two don't share.
//
// What you save is a "look": { base, name, shared, dark, light }, the preset it
// starts from and only what you changed. resolve() turns it into a full spec,
// which Ui.qml turns into what the rest of the QML reads.

var defaults = {
    // colors, one set for dark and one for light
    dark: true,
    bg: "#09090D", bg2: "#111118", card: "#15151C", control: "#1F1F28", line: "#262630",
    text: "#F3F3F7", dim: "#9C9CAA", accent: "#D97757",
    good: "#3DD68C", warn: "#F5C451", bad: "#FF6B6B", info: "#7DD3FC",
    shell: "#2C3541",       // the console's plastic, the network's strip, the mosaic's joints
    tones: ["#1C2B3A", "#17301F", "#3A2E12", "#3A1E16", "#15151C"],   // working, done, waiting, error, idle
    // ---- from here on, dark and light share
    accentSource: "theme",  // theme | claude | kde | wallpaper | album | custom
    customAccent: "#D97757",
    toned: false,           // a session's card takes the color of its state
    frame: "notch",         // notch | panel | mosaic | console
    frameRadius: 28,
    border: 1,              // around the island, 0..3
    nav: "rail",            // rail | words | stars | tabs | side | dock | line | keys | orbit
    buttons: "round",       // round | soft | square
    radius: 14,             // a card's corner, 0..28
    outline: 0,             // a card's border, 0..3
    gap: 8,                 // between cards, 2..16
    islandWidth: 580, pillHeight: 38,
    level: "bar",           // bar | knob | diamonds | blocks | stations | fader
    seeThrough: false,      // the desktop shows through, blurred
    opacity: 1.0,
    pattern: "none",        // none | light | stars | zellige | screen | dots | grid | network | orbits | waves
    patternStrength: 0.5,
    font: "", headFont: "", mono: "", textScale: 1.0,
    niloColor: "",          // "" follows the accent
    motion: "spring"        // still | calm | spring | bouncy
}

// The keys a dark and a light version each have their own of.
var colorKeys = ["bg", "bg2", "card", "control", "line", "text", "dim", "accent", "good", "warn", "bad", "info", "shell", "tones"]

// `ways` are a theme's colorways: ready-made sets of changes to its colors.
var presets = [
    { id: "classic", spec: {}, dark: {},
      light: { bg: "#F3F3F6", bg2: "#E9E9EF", card: "#FFFFFF", control: "#E9E9F0", line: "#D9D9E2", text: "#15151B", dim: "#5C5C6A",
        accent: "#C05A38", good: "#14804F", warn: "#8F5F00", bad: "#C43333", info: "#0B69A3", shell: "#C9CDD6",
        tones: ["#E1F0FB", "#DFF5E9", "#FDF0CF", "#FBDFDC", "#FFFFFF"] }, ways: [] },
    { id: "veilleuse", spec: { nav: "words", radius: 18, gap: 4, islandWidth: 600, pillHeight: 42, border: 0,
        pattern: "light", patternStrength: 0.6, font: "Bricolage Grotesque", headFont: "Bricolage Grotesque", mono: "JetBrains Mono",
        niloColor: "#D97757", motion: "calm" },
      dark: { bg: "#000000", bg2: "#000000", card: "#0E0E11", control: "#1D1D22", line: "#26262D", text: "#FFFFFF", dim: "#A3A3AE", accent: "#F0A07E",
        good: "#6FE3A5", warn: "#FFC85C", bad: "#FF7A6B", info: "#8FE3FF", tones: ["#0C1B22", "#0E2018", "#241B0A", "#26110D", "#0E0E11"] },
      light: { bg: "#FFFCF7", bg2: "#FFFCF7", card: "#FBF4EB", control: "#F3E8DD", line: "#EBDDD0", text: "#1D1512", dim: "#6B5E56", accent: "#B24D28",
        good: "#11754A", warn: "#995000", bad: "#B3352A", info: "#0B6C9C", shell: "#E4D3C4", tones: ["#E3F0F6", "#E0F1E7", "#FBEBCF", "#FADFD8", "#FBF4EB"] },
      ways: [
        { id: "moon", dark: { accent: "#A9BEFF", text: "#F4F6FF", dim: "#9AA3BD" }, light: { accent: "#4159B8", bg: "#F9FAFF", bg2: "#F9FAFF", card: "#EEF1FC", control: "#E2E7F8", line: "#D5DCF1", text: "#141A33", dim: "#566083" } },
        { id: "forest", dark: { accent: "#8FDDB0", text: "#F3FBF6", dim: "#93A89B" }, light: { accent: "#1F7348", bg: "#F9FDF9", bg2: "#F9FDF9", card: "#EBF5EE", control: "#DDEEE3", line: "#CEE3D6", text: "#10231A", dim: "#4E6658" } },
        { id: "rose", dark: { accent: "#FF9EBB", text: "#FFF5F8", dim: "#B49AA4" }, light: { accent: "#B0325C", bg: "#FFFAFB", bg2: "#FFFAFB", card: "#FCEEF2", control: "#F7E0E7", line: "#F0D1DB", text: "#2B1119", dim: "#74535E" } } ] },
    { id: "zellige", spec: { toned: true, frame: "mosaic", nav: "stars", buttons: "square", radius: 2, gap: 5, islandWidth: 640, pillHeight: 44, border: 0,
        level: "diamonds", pattern: "zellige", patternStrength: 1.0, font: "Readex Pro", headFont: "Reem Kufi", mono: "Sometype Mono", niloColor: "#CF5A35" },
      dark: { bg: "#0B1222", bg2: "#0B1222", card: "#1C294B", control: "#2C3B69", line: "#3A4C7D", text: "#F2F5FF", dim: "#A9B5D6", accent: "#F4B63A",
        good: "#59D3A8", warn: "#F4B63A", bad: "#FF9372", info: "#8FA1FF", shell: "#3D53E2", tones: ["#26397E", "#12392F", "#5A4208", "#6B2C1C", "#1C294B"] },
      light: { bg: "#FBFCFA", bg2: "#FBFCFA", card: "#E4EAF8", control: "#FFFFFF", line: "#B9C6E8", text: "#14203A", dim: "#4C5670", accent: "#2F45D0",
        good: "#0B7A5E", warn: "#805300", bad: "#A93616", info: "#2F45D0", shell: "#2F45D0", tones: ["#CBD6FA", "#CDE9DD", "#FBD581", "#F3C4B2", "#E4EAF8"] },
      ways: [
        { id: "chefchaouen", dark: { shell: "#1F7FD1", accent: "#7CC4FF", bg: "#071626", bg2: "#071626", card: "#123252", control: "#1D466F", line: "#2A5A89", info: "#7CC4FF" },
          light: { shell: "#1567B8", accent: "#1567B8", bg: "#F6FBFF", bg2: "#F6FBFF", card: "#DCEBF8", line: "#A9CBE8", text: "#0C2B4A", dim: "#41617F", info: "#1567B8", tones: ["#BFDDF5", "#C6E9E6", "#F6D77E", "#F1C6BC", "#DCEBF8"] } },
        { id: "marrakech", dark: { shell: "#A93F1F", accent: "#F5A06B", bg: "#1C0D08", bg2: "#1C0D08", card: "#43201A", control: "#5C2F25", line: "#774234", text: "#FFF1E6", dim: "#DDB4A0", info: "#F5A06B", tones: ["#5C2F1C", "#3B3A12", "#63440C", "#71261A", "#43201A"] },
          light: { shell: "#A93F1F", accent: "#A93F1F", bg: "#FFF9F2", bg2: "#FFF9F2", card: "#F6E2D2", line: "#E0BB9E", text: "#3A1810", dim: "#754B3B", good: "#486118", info: "#A93F1F", tones: ["#F2C9A8", "#DCE3B8", "#F2C666", "#EDAF9B", "#F6E2D2"] } },
        { id: "menthe", dark: { shell: "#0E8A67", accent: "#6FE3B6", bg: "#061A15", bg2: "#061A15", card: "#103A30", control: "#1B5043", line: "#286657", text: "#EFFFF8", dim: "#A2CCBD", info: "#6FE3B6" },
          light: { shell: "#0B7A5E", accent: "#0B7A5E", bg: "#F6FDF9", bg2: "#F6FDF9", card: "#D8F0E5", line: "#A6D8C4", text: "#0B2C22", dim: "#3F6558", info: "#0B7A5E" } } ] },
    { id: "cartouche", spec: { toned: true, frame: "console", frameRadius: 46, nav: "tabs", buttons: "square", radius: 5, outline: 2, islandWidth: 620, pillHeight: 46, border: 0,
        level: "blocks", pattern: "screen", patternStrength: 0.5, font: "Sometype Mono", headFont: "Jersey 15", mono: "Sometype Mono", motion: "bouncy" },
      dark: { bg: "#260E10", bg2: "#260E10", card: "#3A1615", control: "#5A241A", line: "#8F4A33", text: "#FFE6D2", dim: "#F29A72", accent: "#F29A72",
        good: "#FFE6D2", warn: "#F29A72", bad: "#FF8E70", info: "#FFE6D2", shell: "#2C3541", tones: ["#3A1615", "#3A1615", "#6A2A1C", "#6A2A1C", "#260E10"] },
      light: { bg: "#FCE3CC", bg2: "#FCE3CC", card: "#FCE3CC", control: "#F6C5A3", line: "#D98B63", text: "#2B0F12", dim: "#84351F", accent: "#A8472C",
        good: "#2B0F12", warn: "#84351F", bad: "#9A2D18", info: "#2B0F12", shell: "#D9DCE2", tones: ["#FCE3CC", "#FCE3CC", "#F6C09B", "#F2AE8A", "#FCE3CC"] },
      ways: [
        { id: "mint", dark: { bg: "#0E2A1F", bg2: "#0E2A1F", card: "#153B2B", control: "#1F5540", line: "#3E8262", text: "#DDF3C8", dim: "#8CC078", accent: "#8CC078", good: "#DDF3C8", warn: "#B9DE8E", bad: "#FFB08A", info: "#DDF3C8", tones: ["#153B2B", "#153B2B", "#2F6B4B", "#5A4A24", "#0E2A1F"] },
          light: { bg: "#DDF3C8", bg2: "#DDF3C8", card: "#DDF3C8", control: "#B9DFA5", line: "#7DB468", text: "#0E2A1F", dim: "#28603F", accent: "#2F6B4B", good: "#0E2A1F", warn: "#28603F", bad: "#7E3214", info: "#0E2A1F", tones: ["#DDF3C8", "#DDF3C8", "#B4DB9E", "#E4D59A", "#DDF3C8"] } },
        { id: "arcade", dark: { bg: "#1B1030", bg2: "#1B1030", card: "#281845", control: "#3D2567", line: "#6A4BB3", text: "#FFE9F6", dim: "#C4A3F0", accent: "#FF7AC6", good: "#7DF0C4", warn: "#FFD166", bad: "#FF8A98", info: "#8FD3FF", shell: "#3A2A66", tones: ["#1F2A55", "#17403F", "#43266F", "#5A1E45", "#281845"] },
          light: { bg: "#FBEBF7", bg2: "#FBEBF7", card: "#FBEBF7", control: "#EFCDE8", line: "#D39ACB", text: "#2A1040", dim: "#6B3A80", accent: "#A3277A", good: "#0B6B50", warn: "#7A4A00", bad: "#A62440", info: "#2A4FA8", shell: "#CDBCEB", tones: ["#DCE3FB", "#D3F1E6", "#F5D9F0", "#FAD0D8", "#FBEBF7"] } } ] },
    { id: "windows", spec: { frame: "panel", frameRadius: 8, nav: "side", buttons: "soft", radius: 6, outline: 1, islandWidth: 624, level: "knob",
        niloColor: "#D97757", motion: "calm" },
      dark: { bg: "#202228", bg2: "#1C1E23", card: "#2B2E35", control: "#383C44", line: "#3F434C", text: "#FFFFFF", dim: "#C2C5CB", accent: "#60CDFF",
        good: "#6CCB5F", warn: "#FCE100", bad: "#FF99A4", info: "#60CDFF", tones: ["#1E3340", "#23361F", "#3B3712", "#442A2D", "#2B2E35"] },
      light: { bg: "#F3F3F3", bg2: "#EBEEF3", card: "#FFFFFF", control: "#F4F5F7", line: "#DEE0E4", text: "#1A1A1C", dim: "#5C5F66", accent: "#005FB8",
        good: "#0F7B0F", warn: "#8F5500", bad: "#C42B1C", info: "#005FB8", shell: "#D5D8DE", tones: ["#DDEBF7", "#DFF6DD", "#FFF4CE", "#FDE7E9", "#FFFFFF"] },
      ways: [
        { id: "violet", dark: { accent: "#C9B1FF", info: "#C9B1FF" }, light: { accent: "#6B4FB8", info: "#6B4FB8" } },
        { id: "sage", dark: { accent: "#8FD6A8", info: "#8FD6A8" }, light: { accent: "#2E6F4A", info: "#2E6F4A" } } ] },
    { id: "tahoe", spec: { frame: "panel", frameRadius: 30, nav: "rail", radius: 20, outline: 1, islandWidth: 600, pillHeight: 38, seeThrough: true, opacity: 0.72,
        font: "Inter", headFont: "Inter", mono: "JetBrains Mono", niloColor: "#D97757", motion: "spring" },
      dark: { bg: "#123B7E", bg2: "#0A2352", card: "#1DFFFFFF", control: "#2BFFFFFF", line: "#29FFFFFF", text: "#FFFFFF", dim: "#D3E1F5", accent: "#5CB0FF",
        good: "#7CF0A2", warn: "#FFD479", bad: "#FFABA4", info: "#A5DBFF", tones: ["#335AB5FF", "#2E5AF096", "#33FFC850", "#33FF6E64", "#1DFFFFFF"] },
      light: { bg: "#D6E9FB", bg2: "#CFE4F9", card: "#A6FFFFFF", control: "#D9FFFFFF", line: "#1F0E2850", text: "#0E1B2E", dim: "#40526A", accent: "#0068D6",
        good: "#0A6B2D", warn: "#824800", bad: "#B51F16", info: "#0059B8", shell: "#B9D4EE", tones: ["#B3CDE6FF", "#B3CFF2DB", "#B3FCEBC2", "#B3FBD9D5", "#A6FFFFFF"] },
      ways: [
        { id: "graphite", dark: { bg: "#34373E", bg2: "#1C1E23", accent: "#B9C2D0", dim: "#DADDE3", info: "#C9D6EA" }, light: { bg: "#ECEEF1", bg2: "#DFE2E7", accent: "#48505C", dim: "#4B525D", info: "#3D5A80" } },
        { id: "sunset", dark: { bg: "#7A2E4E", bg2: "#3A1636", accent: "#FFB38A", dim: "#F6D9DF", info: "#FFD0B8" }, light: { bg: "#FFE3D3", bg2: "#FBD3DC", accent: "#A83A5C", dim: "#63444F", info: "#8C2F6B", text: "#2C1220" } } ] },
    { id: "depenses", spec: { frame: "panel", frameRadius: 20, nav: "dock", buttons: "soft", radius: 16, outline: 1, islandWidth: 600, pillHeight: 40, level: "knob",
        font: "Figtree", headFont: "Bricolage Grotesque", mono: "JetBrains Mono", niloColor: "#D97757", motion: "calm" },
      dark: { bg: "#101614", bg2: "#101614", card: "#18201D", control: "#222B28", line: "#2C3632", text: "#ECEFEC", dim: "#A9B3AE", accent: "#AAC5C0",
        good: "#54D6A8", warn: "#FFC97A", bad: "#FFB4AB", info: "#8FB3E8", tones: ["#1A2838", "#143028", "#352A14", "#3A1F1C", "#18201D"] },
      light: { bg: "#F5F3EE", bg2: "#F5F3EE", card: "#FFFFFF", control: "#EFECE4", line: "#E2DED4", text: "#16201D", dim: "#4F5A55", accent: "#0E5A4C",
        good: "#0E5A4C", warn: "#7A4A12", bad: "#BA1A1A", info: "#1E4E9B", shell: "#E2DED4", tones: ["#E3EBF7", "#DCEBE6", "#FBEBD3", "#FBE3E0", "#FFFFFF"] },
      ways: [] },
    { id: "ligne", spec: { frame: "panel", frameRadius: 9, border: 3, nav: "line", buttons: "square", radius: 5, outline: 1, islandWidth: 620, level: "stations", pattern: "none",
        font: "Overpass", headFont: "Overpass", mono: "JetBrains Mono", niloColor: "#D97757" },
      dark: { bg: "#0F1624", bg2: "#0F1624", card: "#182236", control: "#2A3957", line: "#2D3A55", text: "#F4F7FC", dim: "#A6B3CB", accent: "#5AA2FF",
        good: "#3DD18C", warn: "#FFD04A", bad: "#FF7A6E", info: "#5AA2FF", shell: "#0A0F1A", tones: ["#16305A", "#123A2C", "#443708", "#4A2020", "#182236"] },
      light: { bg: "#F4F6FA", bg2: "#F4F6FA", card: "#FFFFFF", control: "#E7ECF4", line: "#D5DCE8", text: "#10192B", dim: "#54617A", accent: "#0B5FD0",
        good: "#007A4B", warn: "#805600", bad: "#C22B28", info: "#0B5FD0", shell: "#10192B", tones: ["#DCE9FB", "#D8F0E5", "#FFEDB0", "#FADAD8", "#FFFFFF"] },
      ways: [] },
    { id: "synthe", spec: { frame: "panel", frameRadius: 14, border: 2, nav: "keys", buttons: "soft", radius: 8, outline: 0, islandWidth: 620, pillHeight: 40, level: "fader", pattern: "grid", patternStrength: 0.3,
        font: "Archivo", headFont: "Archivo", mono: "JetBrains Mono", niloColor: "#D97757", motion: "bouncy" },
      dark: { bg: "#24272B", bg2: "#1B1D21", card: "#2C3035", control: "#3B4047", line: "#3E444B", text: "#F1F3F5", dim: "#A9B0B8", accent: "#FF6A2B",
        good: "#55DB94", warn: "#FFD15C", bad: "#FF8A80", info: "#7CBBFF", shell: "#0C0D0F", tones: ["#24384F", "#1F4231", "#4B3E17", "#4E2826", "#2C3035"] },
      light: { bg: "#DDE1E5", bg2: "#CBD0D6", card: "#ECEFF2", control: "#FAFBFC", line: "#C6CCD3", text: "#1C2025", dim: "#4F5760", accent: "#D4430A",
        good: "#0B6A40", warn: "#775000", bad: "#B0241B", info: "#1656B4", shell: "#15181B", tones: ["#D5E3F6", "#D2EBDE", "#FAE7B0", "#F6D2CE", "#ECEFF2"] },
      ways: [] },
    { id: "orbite", spec: { frame: "panel", frameRadius: 30, nav: "orbit", radius: 22, islandWidth: 620, pillHeight: 42, level: "knob", pattern: "orbits", patternStrength: 0.6,
        font: "Instrument Sans", headFont: "Instrument Sans", mono: "JetBrains Mono", niloColor: "#D97757", motion: "spring" },
      dark: { bg: "#171334", bg2: "#0F0C26", card: "#231D4B", control: "#362E70", line: "#3A3270", text: "#F5F1FF", dim: "#B6ADD9", accent: "#FFC46B",
        good: "#7BE0B0", warn: "#FFCB7A", bad: "#FFA19B", info: "#93CEFF", shell: "#463D84", tones: ["#213B63", "#1C4541", "#4B3543", "#51264A", "#231D4B"] },
      light: { bg: "#F4F8FC", bg2: "#E3EDF7", card: "#FFFFFF", control: "#DFE9F5", line: "#D3DEEC", text: "#1B2450", dim: "#5A648C", accent: "#2F3F9E",
        good: "#0E7350", warn: "#8F4C00", bad: "#BB2F26", info: "#1D66AB", shell: "#C5D3E6", tones: ["#DCECFA", "#DBF2E8", "#FDEBD3", "#FBE0DD", "#FFFFFF"] },
      ways: [] },
    { id: "glass", spec: { seeThrough: true, opacity: 0.6 },
      dark: { bg: "#0A0A10", bg2: "#12121A", card: "#12FFFFFF", control: "#1FFFFFFF", line: "#1FFFFFFF" },
      light: { bg: "#F6F8FC", bg2: "#E8ECF4", card: "#99FFFFFF", control: "#CCFFFFFF", line: "#24000000", text: "#12141A", dim: "#454B58", accent: "#A8431F",
        good: "#0F6A41", warn: "#7A4F00", bad: "#AE2A2A", info: "#0A5A8C", shell: "#C9CDD6", tones: ["#B3DCEBFA", "#B3D8F2E4", "#B3FBEBC4", "#B3F9D9D6", "#99FFFFFF"] }, ways: [] },
    { id: "starfall", spec: { pattern: "stars", patternStrength: 0.7 },
      dark: { bg: "#0B0A1E", bg2: "#16112E", card: "#17142F", control: "#211C40", line: "#2A2550" },
      light: { bg: "#EFEBFB", bg2: "#FBE9EC", card: "#FFFFFF", control: "#F1ECFB", line: "#DCD3F0", text: "#1C1636", dim: "#5D5479", accent: "#A84A2C",
        good: "#14724A", warn: "#875500", bad: "#B93030", info: "#3E55B5", shell: "#CFC5EA", tones: ["#E3E7FB", "#DFF3E8", "#FCEDCB", "#FADDDC", "#FFFFFF"] }, ways: [] }
]

// Which choices belong together: "Mix" takes each part from another theme.
var parts = [
    { id: "colors", keys: colorKeys.concat(["accentSource", "customAccent", "toned"]) },
    { id: "frame", keys: ["frame", "frameRadius", "border", "islandWidth", "pillHeight"] },
    { id: "nav", keys: ["nav"] },
    { id: "cards", keys: ["buttons", "radius", "outline", "gap", "level"] },
    { id: "backdrop", keys: ["pattern", "patternStrength", "seeThrough", "opacity"] },
    { id: "text", keys: ["font", "headFont", "mono", "textScale"] },
    { id: "nilo", keys: ["niloColor"] },
    { id: "motion", keys: ["motion"] }
]

var fonts = ["", "Archivo", "Bricolage Grotesque", "Doto", "Figtree", "Hanken Grotesk", "Instrument Sans", "Inter", "Jersey 15", "JetBrains Mono", "Overpass", "Readex Pro", "Reem Kufi", "Sometype Mono"]

var options = {
    accentSource: ["theme", "claude", "kde", "wallpaper", "album", "custom"],
    frame: ["notch", "panel", "mosaic", "console"], nav: ["rail", "words", "stars", "tabs", "side", "dock", "line", "keys", "orbit"],
    buttons: ["round", "soft", "square"], level: ["bar", "knob", "diamonds", "blocks", "stations", "fader"],
    pattern: ["none", "light", "stars", "zellige", "screen", "dots", "grid", "network", "orbits", "waves"],
    motion: ["still", "calm", "spring", "bouncy"]
}
var ranges = {
    frameRadius: [0, 48], border: [0, 3], radius: [0, 28], outline: [0, 3], gap: [2, 16], islandWidth: [560, 700], pillHeight: [34, 54],
    opacity: [0.4, 1], patternStrength: [0, 1], textScale: [0.85, 1.3]
}

function preset(id) {
    for (var i = 0; i < presets.length; i++) if (presets[i].id === id) return presets[i]
    return presets[0]
}
function same(a, b) { return JSON.stringify(a) === JSON.stringify(b) }
function copy(v) { return v === undefined ? {} : JSON.parse(JSON.stringify(v)) }
function put(out, from) { for (var k in from) out[k] = copy(from[k]); return out }

// A look as saved or read from a file, with nothing in it that isn't a choice.
function look(l) {
    l = l || {}
    var out = { base: preset(l.base).id, name: typeof l.name === "string" ? l.name.replace(/[<>]/g, "").slice(0, 40) : "", shared: {}, dark: {}, light: {} }
    var c = clean(l.shared)
    for (var k in c) if (colorKeys.indexOf(k) < 0) out.shared[k] = c[k]
    for (var v of ["dark", "light"]) {
        c = clean(l[v])
        for (k in c) if (colorKeys.indexOf(k) >= 0) out[v][k] = c[k]
    }
    return out
}

function resolve(l, dark) {
    l = look(l)
    var out = copy(defaults), p = preset(l.base), v = dark ? "dark" : "light"
    put(put(put(put(out, p.spec), p[v]), l.shared), l[v])
    out.dark = !!dark
    return out
}

// The look with these choices changed. A color goes to the dark or the light
// version; a choice that is the preset's own again is not kept.
function change(l, changes, dark) {
    var out = look(l), v = dark ? "dark" : "light", from = resolve({ base: out.base }, dark), c = clean(changes)
    for (var k in c) {
        var to = colorKeys.indexOf(k) >= 0 ? out[v] : out.shared
        if (same(c[k], from[k])) delete to[k]; else to[k] = c[k]
    }
    return out
}
function changed(l) { l = look(l); return Object.keys(l.shared).length + Object.keys(l.dark).length + Object.keys(l.light).length }

// What a file or a code brings in is checked choice by choice: an unknown
// name, a color that isn't one or a size out of bounds is left out.
function clean(changes) {
    var out = {}
    // Themes saved before the rename kept the colour under lumoColor.
    if (changes && changes.lumoColor !== undefined && changes.niloColor === undefined) {
        changes = JSON.parse(JSON.stringify(changes)); changes.niloColor = changes.lumoColor; delete changes.lumoColor
    }
    for (var k in changes || {}) {
        if (!Object.prototype.hasOwnProperty.call(defaults, k)) continue
        var v = changes[k], d = defaults[k]
        if (d === undefined || k === "dark" || v === null || v === undefined) continue
        if (options[k]) { if (options[k].indexOf(v) >= 0) out[k] = v }
        else if (ranges[k]) { if (typeof v === "number" && isFinite(v)) out[k] = Math.max(ranges[k][0], Math.min(ranges[k][1], v)) }
        else if (typeof d === "boolean") { if (typeof v === "boolean") out[k] = v }
        else if (k === "tones") {
            var list = []
            for (var i = 0; i < 5 && i < v.length; i++) if (isColor(v[i])) list.push(String(v[i]))
            if (list.length === 5) out[k] = list
        } else if (k === "font" || k === "headFont" || k === "mono") { if (typeof v === "string" && v.length < 80) out[k] = v.replace(/[<>"]/g, "") }
        else if (k === "niloColor" && v === "") out[k] = ""
        else if (isColor(v)) out[k] = String(v)
    }
    return out
}
function isColor(v) { return /^#([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/.test(String(v)) }

// ------------------------------------------------------------ colors
function rgb(c) {
    var s = String(c)
    if (s.length === 9) s = "#" + s.slice(3)
    return [parseInt(s.slice(1, 3), 16), parseInt(s.slice(3, 5), 16), parseInt(s.slice(5, 7), 16)]
}
function hex(r, g, b) {
    function h(v) { v = Math.round(Math.max(0, Math.min(255, v))); return (v < 16 ? "0" : "") + v.toString(16).toUpperCase() }
    return "#" + h(r) + h(g) + h(b)
}
function alphaOf(c) { var s = String(c); return s.length === 9 ? parseInt(s.slice(1, 3), 16) / 255 : 1 }
// a over b, for see-through cards
function over(a, b) { var x = rgb(a), y = rgb(b), k = alphaOf(a); return hex(x[0] * k + y[0] * (1 - k), x[1] * k + y[1] * (1 - k), x[2] * k + y[2] * (1 - k)) }
function mixColor(a, b, k) { var x = rgb(a), y = rgb(b); return hex(x[0] + (y[0] - x[0]) * k, x[1] + (y[1] - x[1]) * k, x[2] + (y[2] - x[2]) * k) }
function luminance(c) {
    var v = rgb(c).map(function (x) { x /= 255; return x <= 0.04045 ? x / 12.92 : Math.pow((x + 0.055) / 1.055, 2.4) })
    return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2]
}
function contrast(a, b) { var x = luminance(a), y = luminance(b); return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05) }
function onColor(c) { return contrast("#FFFFFF", c) >= contrast("#0A0A0C", c) ? "#FFFFFF" : "#0A0A0C" }
// The same color, pushed toward black or white until it reads on `bg`.
function readable(c, bg, ratio) {
    if (contrast(c, bg) >= ratio) return c
    var to = contrast("#FFFFFF", bg) > contrast("#000000", bg) ? "#FFFFFF" : "#000000"
    for (var k = 0.05; k < 1; k += 0.05) { var m = mixColor(c, to, k); if (contrast(m, bg) >= ratio) return m }
    return to
}
function hsl(h, s, l) {
    h = ((h % 360) + 360) % 360
    var c = (1 - Math.abs(2 * l - 1)) * s, x = c * (1 - Math.abs((h / 60) % 2 - 1)), m = l - c / 2
    var t = h < 60 ? [c, x, 0] : h < 120 ? [x, c, 0] : h < 180 ? [0, c, x] : h < 240 ? [0, x, c] : h < 300 ? [x, 0, c] : [c, 0, x]
    return hex((t[0] + m) * 255, (t[1] + m) * 255, (t[2] + m) * 255)
}
function hueOf(c) {
    var v = rgb(c), M = Math.max(v[0], v[1], v[2]), m = Math.min(v[0], v[1], v[2]), d = M - m
    if (d === 0) return 0
    var h = M === v[0] ? ((v[1] - v[2]) / d) % 6 : M === v[1] ? (v[2] - v[0]) / d + 2 : (v[0] - v[1]) / d + 4
    return (h * 60 + 360) % 360
}

// A whole palette from one color, light or dark, that reads everywhere.
function paletteFrom(seed, dark) {
    var h = hueOf(seed), v = rgb(seed), grey = Math.max(v[0], v[1], v[2]) - Math.min(v[0], v[1], v[2]) < 14, s = grey ? 0.03 : 1
    var out = dark ? {
        bg: hsl(h, 0.32 * s, 0.07), bg2: hsl(h, 0.34 * s, 0.10), card: hsl(h, 0.28 * s, 0.14), control: hsl(h, 0.26 * s, 0.21),
        line: hsl(h, 0.24 * s, 0.27), text: hsl(h, 0.35 * s, 0.96), dim: hsl(h, 0.16 * s, 0.72),
        good: "#6FE0A8", warn: "#FFCF70", bad: "#FF9185", info: hsl(h, 0.8 * s, 0.78), shell: hsl(h, 0.45 * s, 0.32),
        tones: [hsl(h, 0.40 * s, 0.22), "#1C4635", "#52411A", "#582A28", hsl(h, 0.28 * s, 0.14)]
    } : {
        bg: hsl(h, 0.50 * s, 0.97), bg2: hsl(h, 0.46 * s, 0.94), card: hsl(h, 0.55 * s, 0.91), control: "#FFFFFF",
        line: hsl(h, 0.36 * s, 0.80), text: hsl(h, 0.50 * s, 0.13), dim: hsl(h, 0.22 * s, 0.34),
        good: "#0D6B43", warn: "#7A4C00", bad: "#A52F26", info: hsl(h, 0.65 * s, 0.32), shell: hsl(h, 0.55 * s, 0.42),
        tones: [hsl(h, 0.65 * s, 0.86), "#CFEFDD", "#FBE3A6", "#F8CFC8", hsl(h, 0.55 * s, 0.91)]
    }
    out.accent = readable(String(seed), out.bg, 3.2)
    return out
}

// The pairs that must read, with their ratio: the page warns below 4.5
// (3 for the accent, which only colors large things).
function checks(s) {
    var ground = String(s.bg), out = []
    function pair(key, on, bg, need) { out.push({ key: key, on: on, ratio: contrast(over(String(s[key]), bg), bg), need: need }) }
    pair("text", "bg", ground, 4.5); pair("dim", "bg", ground, 4.5); pair("accent", "bg", ground, 3)
    var card = over(String(s.card), ground)
    pair("text", "card", card, 4.5); pair("dim", "card", card, 4.5)
    for (var k of ["good", "warn", "bad", "info"]) pair(k, "card", card, 3)
    if (s.toned) for (var i = 0; i < 5; i++) pair("text", "tone" + i, over(String(s.tones[i]), ground), 4.5)
    return out
}
function fixContrast(s) {
    var out = {}, ground = String(s.bg), card = over(String(s.card), ground)
    // a card so far from the background that no text reads on both comes closer
    function both(c) { return contrast(c, ground) >= 4.5 && contrast(c, card) >= 4.5 }
    for (var n = 0; n < 20 && !both("#000000") && !both("#FFFFFF"); n++) out.card = card = n < 19 ? mixColor(card, ground, 0.15) : ground
    function onBoth(c) {
        if (both(c)) return c
        var to = both("#FFFFFF") && (!both("#000000") || contrast("#FFFFFF", ground) > contrast("#000000", ground)) ? "#FFFFFF" : "#000000"
        for (var k = 0.05; k < 1; k += 0.05) { var m = mixColor(c, to, k); if (both(m)) return m }
        return to
    }
    out.text = onBoth(String(s.text))
    out.dim = onBoth(String(s.dim))
    out.accent = readable(String(s.accent), ground, 3)
    for (var k of ["good", "warn", "bad", "info"]) out[k] = readable(String(s[k]), card, 3)
    if (s.toned) {
        out.tones = copy(s.tones)
        for (var i = 0; i < 5; i++) for (var j = 0; j < 20 && contrast(out.text, over(out.tones[i], ground)) < 4.5; j++) out.tones[i] = j < 19 ? mixColor(over(out.tones[i], ground), ground, 0.15) : ground
    }
    return out
}

function partOf(id) { for (var i = 0; i < parts.length; i++) if (parts[i].id === id) return parts[i]; return parts[0] }

// Takes one part of another look, in dark and in light.
function take(l, part, from) {
    var out = look(l), keys = partOf(part).keys
    for (var dark of [true, false]) {
        var spec = resolve(from, dark), ch = {}
        for (var i = 0; i < keys.length; i++) ch[keys[i]] = spec[keys[i]]
        out = change(out, ch, dark)
    }
    return out
}
// The theme a part comes from as it stands, or "" once you've changed it.
function sourceOf(l, part) {
    var keys = partOf(part).keys, d = resolve(l, true), w = resolve(l, false)
    for (var p = 0; p < presets.length; p++) {
        var a = resolve({ base: presets[p].id }, true), b = resolve({ base: presets[p].id }, false)
        if (keys.every(function (k) { return same(a[k], d[k]) && same(b[k], w[k]) })) return presets[p].id
    }
    return ""
}

// "Surprise me": each unlocked part from a random theme, with colors built
// around one hue. Never something you can't read.
function surprise(l, locked) {
    function any(a) { return a[Math.floor(Math.random() * a.length)] }
    var out = look(l)
    for (var i = 0; i < parts.length; i++) {
        var id = parts[i].id
        if (locked.indexOf(id) >= 0) continue
        if (id !== "colors") { out = take(out, id, { base: any(presets).id }); continue }
        var seed = hsl(Math.random() * 360, 0.55 + Math.random() * 0.35, 0.5 + Math.random() * 0.12)
        out = change(out, { accentSource: "theme", toned: Math.random() < 0.4 }, true)
        for (var dark of [true, false]) out = change(out, paletteFrom(seed, dark), dark)
    }
    for (dark of [true, false]) out = change(out, fixContrast(resolve(out, dark)), dark)
    return out
}
