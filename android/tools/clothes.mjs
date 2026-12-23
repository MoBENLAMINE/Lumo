// Makes android/common/…/ui/Clothes.kt from the computer's wardrobe, so Lumo wears the
// same clothes on the phone and the watch. Run it after changing qml/Clothes.js:
//     node android/tools/clothes.mjs            (add --svg out.html to look at them)
// The older pieces, which qml/Outfit.qml draws by hand, are written here with the same
// shapes: keep them in step with it by hand. Beyond Clothes.js, a shape here may have
// `h` (its gradient runs left to right) and `dash`.
import { readFileSync, writeFileSync } from "node:fs"
import { fileURLToPath } from "node:url"

const at = path => fileURLToPath(new URL("../../" + path, import.meta.url))
const source = readFileSync(at("qml/Clothes.js"), "utf8").replace(".pragma library", "")
const { heads, outfits, p, line, disc, box } = new Function(source + "\nreturn { heads, outfits, p, line, disc, box }")()

const poly = (points, f, more) => p("M" + points.map(q => q.map(n => +n.toFixed(2)).join(" ")).join("L") + "Z", f, more)
/** A box turned by `deg` around a point. */
function turned(x, y, w, h, cx, cy, deg, f, more) {
    const a = deg * Math.PI / 180, c = Math.cos(a), s = Math.sin(a)
    return poly([[x, y], [x + w, y], [x + w, y + h], [x, y + h]].map(([px, py]) =>
        [cx + (px - cx) * c - (py - cy) * s, cy + (px - cx) * s + (py - cy) * c]), f, more)
}
const star = (x, y, ro, ri) => Array.from({ length: 10 }, (_, i) => {
    const a = -Math.PI / 2 + i * Math.PI / 5, r = i % 2 ? ri : ro
    return [x + r * Math.cos(a), y + r * Math.sin(a)]
})
const around = (n, off, r, size, colors) => Array.from({ length: n }, (_, i) => {
    const a = (i + off) * 2 * Math.PI / n
    return disc(+(50 + r * Math.cos(a)).toFixed(2), +(52 + r * Math.sin(a)).toFixed(2), size, colors[i % colors.length])
})

Object.assign(heads, {
    crown: { front: [
        p("M21 16L19 -7L27.5 3.5L34.5 -12L42 3L50 -20L58 3L65.5 -12L72.5 3.5L81 -7L79 16Z", "#FFE48A", { f2: "#E9A923", s: "#A8781A", w: 1.8 }),
        box(20.5, 9.5, 59, 6.5, 2.2, "#D99A1E"),
        disc(50, 12.7, 3.2, "#E5384F"), disc(34, 12.7, 2.2, "#3D8BFF"), disc(66, 12.7, 2.2, "#2EC27E"),
        disc(19, -7.5, 2.5, "#FFF4D6"), disc(34.5, -12.5, 2.5, "#FFF4D6"), disc(50, -21, 3, "#FFF4D6"), disc(65.5, -12.5, 2.5, "#FFF4D6"), disc(81, -7.5, 2.5, "#FFF4D6")] },
    tarbouche: { front: [
        p("M25 16L32 -20Q50 -17 68 -20L75 16Q50 21 25 16Z", "#D8343C", { f2: "#8C121B", h: true, s: "#6E0E16", w: 1.6 }),
        box(32, -23.5, 36, 7, 3.5, "#A3161F", { s: "#6E0E16", w: 1.4 }),
        disc(50, -20, 2.2, "#111114"), line("M50 -20Q67 -23 71 -10L74.5 0", "#111114", 2.8), disc(74.5, 0, 3.4, "#111114"),
        poly([[71.5, 1], [77.5, 1], [84, 27], [79, 29], [74.5, 30], [70, 29], [66, 27]], "#141417"),
        line("M70.5 7L67.8 26M73 7L72.3 27M76 7L77 27M78.5 7L81.4 26", "#4A4A55", 0.9, { o: 0.8 })] },
    lion: {
        back: [...around(14, 0, 44, 17, ["#7A3E0E", "#9C5216"]), ...around(14, 0.5, 38, 14, ["#C2711C"]),
               disc(22, 6, 11, "#7A3E0E"), disc(78, 6, 11, "#7A3E0E"), disc(22, 6, 5.5, "#F3C27A"), disc(78, 6, 5.5, "#F3C27A")],
        front: [poly([[36, 10], [42, -2], [47, 7], [53, -5], [58, 7], [64, -1], [66, 10]], "#9C5216")] },
    student: { front: [
        ...[[0, 0, 7.5, 6, "#FF8FB1"], [0, 5.5, 7.5, 3.5, "#B9BEC8"], [0, 9, 7.5, 24, "#F6C334"]].map(([x, y, w, h, f]) => turned(79 + x, -6 + y, w, h, 82.75, 15, 28, f)),
        ...[[[[79, 27], [86.5, 27], [82.75, 36]], "#F0CDA0"], [[[81.5, 33.5], [84, 33.5], [82.75, 36]], "#2A2A33"]].map(([q, f]) => {
            const a = 28 * Math.PI / 180
            return poly(q.map(([x, y]) => [82.75 + (x - 82.75) * Math.cos(a) - (y - 15) * Math.sin(a), 15 + (x - 82.75) * Math.sin(a) + (y - 15) * Math.cos(a)]), f)
        }),
        disc(34.3, 44, 13, "transparent", { s: "#E0A85A", w: 3 }), disc(65.7, 44, 13, "transparent", { s: "#E0A85A", w: 3 }),
        line("M48.6 42.9H51.4", "#E0A85A", 2.8)] },
    engineer: { front: [
        p("M14 15C14 -24 86 -24 86 15Z", "#FFD84D", { f2: "#E0A300", h: true, s: "#B98A00", w: 1.6 }),
        box(45.5, -14, 9, 29, 4.5, "#FFE27A"), box(5, 12, 90, 7.5, 3.75, "#F2B300", { s: "#B98A00", w: 1.4 }),
        line("M26.5 -0.5L33.5 -4.5", "#FFFFFF", 4.6, { o: 0.45 })] },
    military: { front: [
        p("M20 10Q3 4 6 -7Q50 -22 94 -7Q97 4 80 10Z", "#2A3049", { f2: "#141826", s: "#07080C", w: 1.6 }),
        box(20, 7, 60, 9, 2, "#0D0F16"), p("M19 15H81Q50 30 19 15Z", "#2C2C33", { f2: "#08080A" }),
        box(21, 13.5, 58, 2.6, 1.3, "#E2B84E"),
        disc(50, 0, 7.5, "#E8C15A"), disc(50, 0, 5, "#C1272D"), poly(star(50, 0.4, 3.8, 1.6), "#1E8A44")] },
    headphones: { front: [
        line("M6 44A45 50 0 0 1 94 44", "#24242C", 8.5), line("M14 20A42 42 0 0 1 86 20", "#4A4A58", 2.5),
        ...[-5, 87].flatMap(x => [box(x, 33, 18, 30, 8, "#34343F", { f2: "#18181E", s: "#0E0E12", w: 2 }),
                                  box(x + 4.5, 40.5, 9, 15, 4.5, "transparent", { s: "#8FE3FF", w: 2.2, o: 0.9 })])] },
    sunglasses: { front: [
        ...[34.5, 65.5].flatMap(x => [box(x - 15, 33.5, 30, 20, 9, "#1E1730", { f2: "#E0775A", s: "#E5BE5C", w: 2.2 }),
                                      line(`M${x - 8} 40.8L${x - 1} 38`, "#FFFFFF", 2.4, { o: 0.55 })]),
        box(47, 38, 6, 2.4, 1.2, "#E5BE5C")] },
    wizard: { front: [
        poly([[22, 12], [40, -22], [47, -42], [60, -36], [56, -28], [78, 12]], "#4B3AA8", { s: "#2E2370", w: 1.8 }),
        box(8, 9, 84, 9, 4.5, "#3A2C8C"), box(23, 4.5, 54, 5, 0, "#E9B93A"),
        disc(40, -5, 2.2, "#FFE48A"), disc(55, -12, 2.8, "#FFE48A"), disc(62, 0, 1.8, "#FFE48A"), disc(47, -24, 1.8, "#FFE48A")] },
    astronaut: { front: [
        box(5.5, 4.5, 89, 71, 32, "#BFE6FF", { o: 0.12 }), box(5.5, 4.5, 89, 71, 32, "transparent", { s: "#E8ECF3", w: 5 }),
        line("M20 21L38 13", "#FFFFFF", 4.4, { o: 0.7 }), box(86, -12, 2.5, 20, 0, "#C9CFDA"), disc(87.2, -13, 3.5, "#FF6B6B")] },
})
const cord = "M88 56C86 84 48 84 40 72"
Object.assign(outfits, {
    military: { front: [
        p("M5.5 70.5H94.5A24 24 0 0 1 70.5 86.1H29.5A24 24 0 0 1 5.5 70.5Z", "#232A40", { f2: "#141826" }),
        box(5.5, 70.5, 89, 2, 0, "#E2B84E"), disc(50, 74.5, 1.9, "#F0C95A"), disc(50, 81, 1.9, "#F0C95A"),
        line(cord, "#151519", 4.2), line(cord, "#C8202C", 4.2, { dash: 4.6 }), box(38.5, 72, 3, 8, 1.5, "#E2B84E"),
        ...[[-1, -0.5], [85, 93.5]].flatMap(([board, glove]) => [box(board, 48, 16, 5.5, 2.7, "#C8202C", { s: "#E2B84E", w: 1.2 }),
                                                                  box(glove, 56.5, 7, 8, 2.8, "#F4F4F6", { s: "#C9C9D0", w: 0.8 })])] },
    medal: { front: [
        poly([[40, 68], [49, 68], [53, 82], [47, 82]], "#3B6FE0"), poly([[60, 68], [51, 68], [47, 82], [53, 82]], "#E24A4A"),
        disc(50, 86, 8.7, "#E9A923", { s: "#A8781A", w: 1.6 }), poly(star(50, 86.3, 6.8, 2.9), "#FFF0B8")] },
    astronaut: { back: [box(-4, 20, 108, 62, 10, "#C9CFDA")] },
})

// ------------------------------------------------------------ Kotlin
const color = c => !c || c === "transparent" ? "0" : "0xFF" + c.slice(1).toUpperCase()
function shape(q) {
    const out = [JSON.stringify(q.d), color(q.f)]
    if (q.f2) out.push("to = " + color(q.f2))
    if (q.h) out.push("across = true")
    if (q.s) out.push("stroke = " + color(q.s), `width = ${q.w}f`)
    if (q.o) out.push(`alpha = ${q.o}f`)
    if (q.dash) out.push(`dash = ${q.dash}f`)
    return `        Cloth(${out.join(", ")}),`
}
const layer = (name, list) => list && list.length ? [`    ${name} = listOf(`, ...list.map(shape), "    ),"] : []
const piece = (id, q) => {
    const arm = q.arm || {}, leg = q.leg || {}, more = []
    if (arm.c || arm.cuff || arm.band) more.push(`    arm = Arm(${color(arm.c)}, ${color(arm.cuff)}, ${color(arm.band)}),`)
    if (Object.keys(leg).length) more.push(`    leg = Leg(${color(leg.c)}, ${leg.to || 1}f, ${color(leg.hem)}, ${color(leg.shoe)}, ${color(leg.sole)}, ${!!leg.low}),`)
    return [`private fun ${id}() = Piece(`, ...layer("back", q.back), ...layer("body", q.body), ...layer("front", q.front), ...more, ")", ""]
}
const upper = s => s[0].toUpperCase() + s.slice(1)
const kotlin = `package io.github.mobenlamine.lumo.companion.ui

// Made by android/tools/clothes.mjs from the computer's qml/Clothes.js: change it there.

private val made = HashMap<String, Piece?>()

/** What Lumo wears on his head, by the computer's name for it; null for nothing, or for what this app doesn't know yet. */
internal fun headPiece(id: String): Piece? = made.getOrPut("head $id") {
    when (id) {
${Object.keys(heads).map(id => `        "${id}" -> head${upper(id)}()`).join("\n")}
        else -> null
    }
}

/** What he wears on his body. */
internal fun outfitPiece(id: String): Piece? = made.getOrPut("outfit $id") {
    when (id) {
${Object.keys(outfits).map(id => `        "${id}" -> outfit${upper(id)}()`).join("\n")}
        else -> null
    }
}

${[...Object.entries(heads).map(([id, q]) => piece("head" + upper(id), q)), ...Object.entries(outfits).map(([id, q]) => piece("outfit" + upper(id), q))].flat().join("\n").trimEnd()}
`
writeFileSync(at("android/common/src/io/github/mobenlamine/lumo/companion/ui/Clothes.kt"), kotlin)

// ------------------------------------------------------------ a look at them
const out = process.argv.indexOf("--svg")
if (out > 0) {
    let n = 0
    const draw = list => (list || []).map(q => {
        const id = "g" + n++, grad = q.f2 ? `<linearGradient id="${id}" ${q.h ? "" : 'x2="0" y2="1"'}><stop stop-color="${q.f}"/><stop offset="1" stop-color="${q.f2}"/></linearGradient>` : ""
        return `${grad}<path d="${q.d}" fill-rule="evenodd" fill="${q.f2 ? `url(#${id})` : q.f === "transparent" ? "none" : q.f}" stroke="${q.s || "none"}" stroke-width="${q.w || 0}" stroke-linecap="${q.dash ? "butt" : "round"}" stroke-linejoin="round" ${q.dash ? `stroke-dasharray="${q.dash}"` : ""} opacity="${q.o || 1}"/>`
    }).join("")
    const lumo = (h, o) => `<svg width="180" height="200" viewBox="-30 -50 160 155">${draw(o.back)}${draw(h.back)}
        <g fill="#C05F45">${[20, 34, 57, 71].map(x => `<rect x="${x}" y="80" width="9" height="17" rx="3"/>`).join("")}<rect y="50" width="14" height="14" rx="5"/><rect x="86" y="50" width="14" height="14" rx="5"/></g>
        <rect x="5.5" y="3.5" width="89" height="82.5" rx="24" fill="#D97757"/>${draw(o.body)}${draw(h.body)}<rect x="13" y="22" width="74" height="48" rx="21.5" fill="#101018"/>
        <rect x="27" y="33" width="14" height="21" rx="6" fill="#EEF8FF"/><rect x="59" y="33" width="14" height="21" rx="6" fill="#EEF8FF"/>${draw(o.front)}${draw(h.front)}</svg>`
    writeFileSync(process.argv[out + 1], `<body style="background:#334">${Object.values(heads).map(h => lumo(h, {})).join("")}<hr>${Object.values(outfits).map(o => lumo({}, o)).join("")}`)
}
