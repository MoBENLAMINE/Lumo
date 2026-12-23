.pragma library
// Lumo's wardrobe, in two halves: what goes on the head and what goes on the
// body. Drawn as plain shapes in a 100 × 100 square, the one Lumo's body fills:
// the body spans 5…95 × 4…86, its screen 13…87 × 22…70, the four legs end at 97.
// Outfit.qml draws them, at any size, in three layers:
//   back   behind the body         (hair, a hood, swords)
//   body   on it, under the screen (a tunic, a belt)
//   front  over everything         (a hat, a fringe)
// A shape: { d: path, f: fill, f2: fill at the bottom, s: stroke, w: its width, o: opacity }
// An outfit also says how the side nubs and the legs are dressed (Mascot.qml):
//   arm { c: sleeve, cuff, band: around the right one }
//   leg { c: trousers, to: how far down 0…1, hem, shoe, sole, low: a shoe, not a boot }

function p(d, f, more) { var o = { d: d, f: f || "transparent" }; for (var k in more || {}) o[k] = more[k]; return o }
function line(d, s, w, more) { return p(d, "transparent", Object.assign({ s: s, w: w }, more || {})) }
function disc(x, y, r, f, more) { return p("M" + (x - r) + " " + y + "a" + r + " " + r + " 0 1 0 " + 2 * r + " 0a" + r + " " + r + " 0 1 0 " + -2 * r + " 0Z", f, more) }
function box(x, y, w, h, r, f, more) {
    r = Math.min(r, w / 2, h / 2)
    return p("M" + (x + r) + " " + y + "H" + (x + w - r) + "a" + r + " " + r + " 0 0 1 " + r + " " + r + "V" + (y + h - r) + "a" + r + " " + r + " 0 0 1 " + -r + " " + r
             + "H" + (x + r) + "a" + r + " " + r + " 0 0 1 " + -r + " " + -r + "V" + (y + r) + "a" + r + " " + r + " 0 0 1 " + r + " " + -r + "Z", f, more)
}
// Hair: valley, tip, valley, tip… The edges bow out a little (b), like locks.
function locks(pts, b, close) {
    var d = "M" + pts[0][0] + " " + pts[0][1]
    for (var i = 1; i < pts.length; i++) {
        var a = pts[i - 1], c = pts[i], k = (i % 2 ? 1 : -1) * b, mx = (a[0] + c[0]) / 2 + (c[1] - a[1]) * k, my = (a[1] + c[1]) / 2 - (c[0] - a[0]) * k
        d += "Q" + mx.toFixed(2) + " " + my.toFixed(2) + " " + c[0] + " " + c[1]
    }
    return d + (close || "Z")
}
// The lower part of the body, up to `top` on its sides: what a tunic covers.
function tunic(top, bottom) {
    var b = bottom || 86.8
    return "M4.7 " + top + "V62.2A24.6 24.6 0 0 0 29.3 " + b + "H70.7A24.6 24.6 0 0 0 95.3 62.2V" + top + "Q50 " + (top + 20) + " 4.7 " + top + "Z"
}

// Hair on the top of the head: the body's own outline, then the fringe, a list
// of points from the right temple to the left one.
function fringe(pts, b) { return "M4 29V28A25 25 0 0 1 29 2.6H71A25 25 0 0 1 96 28V29" + locks(pts, b, "").replace("M", "L") + "Z" }

var heads = {
    goku: {
        back: [p(locks([[14, 30], [-19, 26], [3, 13], [-27, -8], [12, -7], [8, -45], [38, -14], [62, -52], [66, -15], [106, -39], [88, -4], [126, -7], [97, 13], [116, 31], [86, 30]], -0.12), "#1B1B25", { s: "#3E3E52", w: 1.5 }),
               line("M17 -14Q15 -26 14 -33M62 -20Q63 -34 62 -41M84 -12Q92 -23 97 -28", "#4C4C66", 2, { o: 0.75 })],
        front: [p(fringe([[96, 29], [88, 13], [80, 28], [71, 11], [61, 25], [54, 10], [44, 30], [38, 11], [28, 25], [21, 12], [12, 27], [9, 19], [4, 29]], -0.07), "#1B1B25"),
                line("M30 4.5Q38 1.5 46 1.5M58 1.5Q66 1.6 72 4.5", "#4C4C66", 2, { o: 0.75 })]
    },
    // the Leaf headband, and the whisker marks on the cheeks
    naruto: {
        back: [p(locks([[10, 34], [-13, 31], [2, 20], [-19, 7], [6, 3], [-8, -20], [21, -10], [25, -37], [43, -16], [55, -42], [63, -15], [84, -33], [83, -8], [111, -14], [96, 6], [119, 13], [98, 21], [112, 33], [90, 34]], -0.09), "#FFD23A", { f2: "#F6B21C", s: "#C98607", w: 1.5 }),
               line("M23 -14Q24 -24 25 -29M56 -20Q56 -29 56 -34M79 -14Q82 -22 83 -26", "#FFF0A8", 2.2, { o: 0.9 })],
        front: [p("M4.4 25C5 12 16 2.4 29 2.4H71C84 2.4 95 12 95.6 25Q50 -4 4.4 25Z", "#FFCB2E"),
                line("M31 4.5Q38 2.6 45 2.6", "#FFF0A8", 2.2, { o: 0.9 }),
                p("M4.2 29V27.5C4.6 21 7.4 15.6 11.5 11.4Q50 1.5 88.5 11.4C92.6 15.6 95.4 21 95.8 27.5V29Q50 14 4.2 29Z", "#24479A", { f2: "#1A3778" }),
                box(28, 5.4, 44, 14.2, 3, "#DDE3EA", { f2: "#A9B3C0", s: "#69748A", w: 1.1 }),
                // the Leaf: a swirl, its tip and its stem
                line("M49.4 13.1a1.9 1.9 0 1 1 1.9 -2.5a4.3 4.3 0 1 1 -7.4 3.1c-1.3 1.2 -2.7 2 -4.4 2.3c2.6 0.9 5.4 0.9 7.6 0M53.9 8.9L58.6 7.2L55.2 12", "#3A465C", 1.35),
                disc(31.2, 12.5, 0.9, "#69748A"), disc(68.8, 12.5, 0.9, "#69748A"),
                line("M17.6 50.5L25 52M17.4 55L25 55.6M18.8 59.4L25.6 58.8M82.4 50.5L75 52M82.6 55L75 55.6M81.2 59.4L74.4 58.8", "#FFB48F", 1.5, { o: 0.85 })]
    },
    // the straw hat, some hair under it, the scar under the eye
    luffy: {
        back: [p("M-18 9Q50 34 118 9Q50 -14 -18 9Z", "#C98F33")],
        front: [p("M4 31V28A25 25 0 0 1 29 2.6H71A25 25 0 0 1 96 28V31Q92 25 90 18L82 26.5L75 17L66 25L57 17L49 27L42 17L33 25L26 17L17 26.5L10 18Q8 25 4 31Z", "#17171F"),
                p("M-18 9C-18 2 14 -3 50 -3S118 2 118 9S86 19.5 50 19.5S-18 16 -18 9Z", "#FFD873", { f2: "#E8AE42", s: "#B07A24", w: 1.4 }),
                p("M13 6.5C10 -36 90 -36 87 6.5Q50 17 13 6.5Z", "#FFE08A", { f2: "#EDB94F", s: "#B07A24", w: 1.4 }),
                p("M13 6.5Q12.4 -1 14.4 -7.6Q50 2.6 85.6 -7.6Q87.6 -1 87 6.5Q50 17 13 6.5Z", "#DB3434", { f2: "#B81F24" }),
                line("M23 -14Q50 -6.5 77 -14M31 -20.6Q50 -15.4 69 -20.6M-8 10Q6 14.6 17 15.6M83 15.6Q97 14.4 108 10M38 -22.5V-3.5M50 -24V-2.6M62 -22.5V-3.5", "#B07A24", 1, { o: 0.5 }),
                line("M26 59.6H36.6M28.8 57.4V61.8M33.6 57.4V61.8", "#FFB48F", 1.5)]
    },
    zoro: {
        back: [],
        front: [p("M4 30V28C1 20 1 14 3 9L-1 5L8 2L6 -5L17 -4L19 -12L30 -7L37 -15L45 -8L55 -15L62 -7.5L73 -12L77 -4L88 -5.5L89 2L99 5L96 11C98.6 17 98 23 96 30Q93 21 87 16L79 20.5L72 14.5L62 20L52 14.5L41 20L31 14.5L21 20.5L13 16Q7 21 4 30Z", "#6DBB55", { f2: "#4A9440", s: "#2C6A2C", w: 1.4 }),
                line("M24 -2L22 5M37 -8L36 0M50 -7V1M63 -5L65 2M77 0L80 6", "#A6E08B", 1.8, { o: 0.8 }),
                // three earrings, on his left ear
                p("M96.5 34q3.2 4 0 8q-3.2 -4 0 -8ZM96.5 42.5q3.2 4 0 8q-3.2 -4 0 -8ZM96.5 51q3.2 4 0 8q-3.2 -4 0 -8Z", "#FFD24A", { s: "#A87814", w: 0.8 })]
    },
    // longer hair, tied up, and the closed eye's scar
    zorowano: {
        back: [p(locks([[44, 2], [33, -17], [38, -19], [33, -38], [45, -29], [52, -46], [57, -29], [70, -36], [63, -19], [68, -16], [57, 2]], -0.05), "#5DAA48", { s: "#2C6A2C", w: 1.4 }),
               line("M45 -22L42 -30M52 -22L52 -36M59 -22L64 -30", "#A6E08B", 1.6, { o: 0.8 })],
        front: [box(43.5, -12, 14, 6.5, 2.5, "#F6F3EA", { s: "#B9B3A2", w: 0.9 }),
                p("M4 33V28A25 25 0 0 1 24 3.2Q36 -7.5 50 -7.5T76 3.2A25 25 0 0 1 96 28V33Q93 22 85 17L80 26L72 15.5L58 20L50 14L42 20L28 15.5L20 26L15 17Q7 22 4 33Z", "#6DBB55", { f2: "#4A9440", s: "#2C6A2C", w: 1.4 }),
                line("M33 1Q41 -4 47 -5M53 -5Q60 -4 67 1M24 8Q32 1 36 0M76 8Q68 1 64 0", "#A6E08B", 1.6, { o: 0.7 }),
                p("M96.5 36q3.2 4 0 8q-3.2 -4 0 -8ZM96.5 44.5q3.2 4 0 8q-3.2 -4 0 -8ZM96.5 53q3.2 4 0 8q-3.2 -4 0 -8Z", "#FFD24A", { s: "#A87814", w: 0.8 }),
                line("M68.5 28Q65 44 63.5 60", "#0D0D13", 4.4), line("M68.5 28Q65 44 63.5 60", "#FFB48F", 2)]
    },
    // the pointed hood of the jellaba, up, edged with sfifa
    jellaba: {
        back: [],
        front: [p("M50 -36C62 -22 80 -12 90 4C101 21 101 48 96 66Q93 76 84 81Q50 90 16 81Q7 76 4 66C-1 48 -1 21 10 4C20 -12 38 -22 50 -36Z"
                  + "M35 17A25 25 0 0 0 10 42V51A24 24 0 0 0 34 75H66A24 24 0 0 0 90 51V42A25 25 0 0 0 65 17Z", "#FFFFFF", { f2: "#E9E4D8", s: "#C9C2B0", w: 1.2 }),
                line("M35 17A25 25 0 0 0 10 42V51A24 24 0 0 0 34 75H66A24 24 0 0 0 90 51V42A25 25 0 0 0 65 17Z", "#C79A3E", 2.2),
                line("M50 -34V16", "#C79A3E", 1.5), line("M24 -4Q36 -12 43 -21M76 -4Q64 -12 57 -21", "#D5CEBD", 1.5)]
    }
}

// Zoro's three swords, through his belt: the hilts on the left, the sheaths behind him.
function sword(x, y, a, sheath, hilt, wrap) {
    var c = Math.cos(a), s = Math.sin(a)
    function at(t) { return (x + c * t).toFixed(2) + " " + (y + s * t).toFixed(2) }
    return [line("M" + at(26) + "L" + at(142), sheath[1], 6.4), line("M" + at(26) + "L" + at(142), sheath[0], 4.4), line("M" + at(0) + "L" + at(22), hilt, 5.4),
            line("M" + at(3) + "L" + at(5) + "M" + at(9) + "L" + at(11) + "M" + at(15) + "L" + at(17), wrap, 3.2),
            p("M" + (x + c * 24 - s * 5.4).toFixed(2) + " " + (y + s * 24 + c * 5.4).toFixed(2) + "L" + (x + c * 24 + s * 5.4).toFixed(2) + " " + (y + s * 24 - c * 5.4).toFixed(2), "transparent", { s: "#E0B040", w: 3.2 })]
}
var swords = [].concat(sword(-23, 53, 0.27, ["#F7F4EC", "#BDB7A6"], "#F7F4EC", "#BDB7A6"),
                       sword(-27, 65, 0.2, ["#C22D36", "#7A141C"], "#8E1F28", "#E8A0A4"),
                       sword(-25, 77, 0.12, ["#33333F", "#101016"], "#33333F", "#8C8CA0"))
// A sun of the haori: a disc and its rays.
function sun(x, y, r) {
    var d = ""
    for (var i = 0; i < 10; i++) { var a = i * Math.PI / 5; d += "M" + (x + Math.cos(a) * r * 0.62).toFixed(2) + " " + (y + Math.sin(a) * r * 0.62).toFixed(2) + "L" + (x + Math.cos(a) * r).toFixed(2) + " " + (y + Math.sin(a) * r).toFixed(2) }
    return [disc(x, y, r * 0.38, "#E5BE5C"), line(d, "#E5BE5C", 1.1)]
}

var outfits = {
    goku: {
        arm: { c: "", cuff: "#23439F" },
        leg: { c: "#F36F16", to: 0.55, shoe: "#23439F", sole: "#F2C84B" },
        body: [
            p(tunic(47), "#FF8A24", { f2: "#EE6410" }),
            line("M4.7 47Q50 67 95.3 47", "#23439F", 3.4),
            p("M31 66H69L50 81.5Z", "#23439F"),
            line("M29.5 68L50 84L70.5 68", "#C44E0A", 1.8),
            // the belt and its knot
            p("M13.6 80.6Q50 85 86.4 80.6Q82 84.6 76 86.9H24Q18 84.6 13.6 80.6Z", "#23439F"),
            // the Turtle School's mark
            disc(77.5, 73.6, 5.1, "#FFFFFF", { s: "#1B1B22", w: 0.9 }),
            line("M75.4 71.2H79.7M77.5 69.9V77M75 73.4H80M75.8 75.5H79.3", "#1B1B22", 0.95)
        ],
        front: [p("M46 81.5h8v5h-8z", "#1B3581"), p("M47 85L43.4 93.4h4L50 87ZM53 85L55 94.6l3.8 -1L55.4 85Z", "#23439F")]
    },
    // the orange and blue tracksuit, its white collar and the swirl
    naruto: {
        arm: { c: "#F9861E", cuff: "#234899" },
        leg: { c: "#F9861E", to: 0.72, shoe: "#20418C", sole: "#141B33", low: true },
        body: [
            p(tunic(44), "#FF9327", { f2: "#F0730F" }),
            p("M4.7 44V60Q17 71 29 74Q50 78 71 74Q83 71 95.3 60V44Q50 64 4.7 44Z", "#24479A"),
            p("M27 67Q50 71 73 67L67 76.5Q50 82 33 76.5Z", "#FBF9F2", { s: "#CFC9BA", w: 0.9 }),
            line("M50 73V86.5", "#FBF9F2", 2.6), line("M50 74V86.5", "#8E98AA", 1.1),
            p("M15.6 82.2Q50 86 84.4 82.2Q78 86.8 70.7 86.8H29.3Q22 86.8 15.6 82.2Z", "#24479A"),
            line("M27.6 80.2a1.5 1.5 0 1 1 1.4 -2.1a3.3 3.3 0 1 1 -5.7 2", "#FBF9F2", 1.3)
        ]
    },
    // the open red vest, the blue shorts, the straw sandals
    luffy: {
        arm: {},
        leg: { c: "#3570C8", to: 0.45, hem: "#F4F1E8", shoe: "#C9954A", sole: "#8A5E25", low: true },
        body: [
            p("M4.7 45V62.2A24.6 24.6 0 0 0 29.3 86.8H43Q38.5 78 42 66ZM95.3 45V62.2A24.6 24.6 0 0 1 70.7 86.8H57Q61.5 78 58 66Z", "#E63B3B", { f2: "#C22228" }),
            line("M43 86.8Q38.5 78 42 66M57 86.8Q61.5 78 58 66", "#8F141B", 1.3),
            disc(62.6, 74, 1.5, "#FFD24A"), disc(63.2, 79.4, 1.5, "#FFD24A"),
            p("M20 83.3Q50 86 80 83.3Q75.5 86.8 70.7 87.6H29.3Q24.5 86.8 20 83.3Z", "#3570C8")
        ]
    },
    // white shirt, green haramaki, a bandana on the arm and three swords
    zoro: {
        arm: { c: "", band: "#1F4030" },
        leg: { c: "#20302A", to: 1, shoe: "#101215", sole: "#34373D" },
        back: swords,
        body: [
            p(tunic(47), "#FFFFFF", { f2: "#E7E4DA" }),
            p("M38 68H62L50 78Z", "#D97757"), line("M37 68L50 79L63 68", "#C9C5B7", 1.4),
            p("M9.5 74.5Q50 81.5 90.5 74.5Q84 83 76 86H24Q16 83 9.5 74.5Z", "#4C9A43"),
            line("M12.5 78Q50 84.5 87.5 78M17.5 81.5Q50 87 82.5 81.5", "#2F6E2D", 1.1),
            p("M22 85.2Q50 87 78 85.2L70.7 88H29.3Z", "#20302A")
        ]
    },
    // Wano: a white yukata, a blue sash, a dark green haori with suns
    zorowano: {
        arm: { c: "#1F5A43", cuff: "#17442F" },
        leg: { shoe: "#C9954A", sole: "#6E4A1E", low: true },
        back: swords,
        body: [
            p("M12 60H88L86 92.5Q50 95.5 14 92.5Z", "#FFFFFF", { f2: "#E9E5DA" }),
            p("M39 66H61L51 77Z", "#D97757"), line("M37 66L55 82M63 66L45 82", "#CFC9BA", 1.6), line("M52 87L47 94", "#CFC9BA", 1.5),
            p("M20 79.5Q50 84 80 79.5V85.5Q50 90 20 85.5Z", "#3560B4"), line("M20 82.5Q50 87 80 82.5", "#24478E", 1),
            p("M4.5 43V62Q4 78 1.5 91.5Q12 95.5 27 94Q32 82 27 66Q12 58 4.5 43ZM95.5 43V62Q96 78 98.5 91.5Q88 95.5 73 94Q68 82 73 66Q88 58 95.5 43Z", "#276B50", { f2: "#184534", s: "#0F2E22", w: 1 })
        ].concat(sun(13.5, 82, 6.2), sun(86.5, 82, 6.2))
    },
    // a white jellaba: wide sleeves, sfifa and its little buttons, yellow slippers
    jellaba: {
        arm: { c: "#F5F1E8", cuff: "#E4DDCC" },
        leg: { shoe: "#F2C230", sole: "#B98512", low: true },
        body: [
            p("M4.5 46V60Q4 78 0.5 92Q50 98.5 99.5 92Q96 78 95.5 60V46Q50 66 4.5 46Z", "#FFFFFF", { f2: "#E9E4D8", s: "#C9C2B0", w: 1.2 }),
            line("M21 76Q19 86 16.5 92.5M79 76Q81 86 83.5 92.5", "#D5CEBD", 1.5),
            line("M36 70L50 79L64 70M50 79V95", "#C79A3E", 1.9),
            disc(50, 82.5, 1.5, "#C79A3E"), disc(50, 86.5, 1.5, "#C79A3E"), disc(50, 90.5, 1.5, "#C79A3E"),
            line("M1.4 90Q50 96.3 98.6 90", "#C79A3E", 1.3, { o: 0.8 })
        ]
    }
}

// The top and the bottom of a path, for its gradient. Worked out once.
function span(q) {
    if (q.span) return q.span
    var t = q.d.match(/[a-zA-Z]|-?\d*\.?\d+(?:e-?\d+)?/g), i = 0, c = "", y = 0, y0 = 0, lo = 1e9, hi = -1e9
    function n() { return parseFloat(t[i++]) }
    function at(v) { lo = Math.min(lo, v); hi = Math.max(hi, v) }
    while (i < t.length) {
        if (/[a-zA-Z]/.test(t[i])) c = t[i++]
        var C = c.toUpperCase(), rel = c !== C ? y : 0
        if (C === "Z") { y = y0; continue }
        if (C === "H") { n(); continue }
        if (C === "V") y = rel + n()
        else if (C === "A") { n(); n(); n(); n(); n(); n(); y = rel + n() }
        else {
            var pairs = C === "C" ? 3 : C === "Q" || C === "S" ? 2 : 1
            for (var k = 0; k < pairs; k++) { n(); y = rel + n() }
            if (C === "M") y0 = y
        }
        at(y)
    }
    return q.span = [lo, hi]
}
