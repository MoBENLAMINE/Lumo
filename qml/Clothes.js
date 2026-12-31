.pragma library
// Nilo's wardrobe, in two halves: what goes on the head and what goes on the
// body. Drawn as plain shapes in a 100 × 100 square, the one Nilo's body fills:
// the body spans 5…95 × 4…86, its screen 13…87 × 22…70, the four legs end at 97.
// Outfit.qml draws them, at any size, in three layers:
//   back   behind the body         (a scarf's ends, a cape, a sword)
//   body   on it, under the screen (a tunic, a belt)
//   front  over everything         (a hat, a hood)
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
// The lower part of the body, up to `top` on its sides: what a tunic covers.
function tunic(top, bottom) {
    var b = bottom || 86.8
    return "M4.7 " + top + "V62.2A24.6 24.6 0 0 0 29.3 " + b + "H70.7A24.6 24.6 0 0 0 95.3 62.2V" + top + "Q50 " + (top + 20) + " 4.7 " + top + "Z"
}

var heads = {
    // a night hood that leaves the eyes free, knotted on the side, a moon stitched on it
    ninja: {
        back: [p("M92 30C106 22 114 27 127 14C126 27 118 37 98 38Z", "#5FDCC0", { f2: "#2FA88F", s: "#1C6F60", w: 1.1 }),
               p("M93 33C106 36 110 45 124 45C116 54 102 52 92 40Z", "#4CC9AD", { f2: "#25917B", s: "#1C6F60", w: 1.1 }),
               line("M101 32Q112 29 119 22M102 40Q109 46 116 47.5", "#B8F7E7", 1.2, { o: 0.7 })],
        front: [p("M50 -3C80 -3 98 5 98 30V58C98 75 84 82 50 82S2 75 2 58V30C2 5 20 -3 50 -3Z"
                  + "M30 24A16 16 0 0 0 14 40V44Q14 57.5 28 56.5Q50 53 72 56.5Q86 57.5 86 44V40A16 16 0 0 0 70 24Z", "#5A55A6", { f2: "#363267", s: "#8E89DC", w: 1.3 }),
                line("M30 24A16 16 0 0 0 14 40V44Q14 57.5 28 56.5Q50 53 72 56.5Q86 57.5 86 44V40A16 16 0 0 0 70 24Z", "#2A2654", 1.8),
                // the cloth's folds
                line("M10 62Q30 70 50 66M90 62Q74 73 44 74.5M16 71Q26 76 38 77.5", "#2A2654", 1.5, { o: 0.75 }),
                line("M14 14Q24 4 40 2.6M20 60.6Q34 64.4 48 61.6", "#A7A3EC", 1.5, { o: 0.7 }),
                // the cord and its knot
                p("M2.4 25Q50 8 97.6 25V32Q50 14.6 2.4 32Z", "#5FDCC0", { f2: "#34AF96", s: "#1C6F60", w: 0.9 }),
                box(91, 24, 9.5, 12, 4, "#7CEBD2", { f2: "#34AF96", s: "#1C6F60", w: 1 }),
                p("M53.6 1.4A5.4 5.4 0 1 0 55.4 9.8A4.6 4.6 0 0 1 53.6 1.4Z", "#F3EFC9")]
    },
    // a captain's hat, its brim turned up and braided, over a knotted scarf
    pirate: {
        back: [p("M6 20C-6 22 -9 31 -19 32C-14 39 -3 37 8 28Z", "#D9553F", { f2: "#A93529", s: "#74211A", w: 1 }),
               p("M6 23C-2 30 -2 40 -10 45C-1 47 7 39 10 28Z", "#C8452F", { f2: "#972C22", s: "#74211A", w: 1 })],
        front: [p("M4 27V25Q6 14 14 9H86Q94 14 96 25V27Q50 14 4 27Z", "#E2614A", { f2: "#B63E30", s: "#74211A", w: 0.9 }),
                disc(14, 18.6, 1.7, "#FBEBD0"), disc(27, 15.2, 1.7, "#FBEBD0"), disc(73, 15.2, 1.7, "#FBEBD0"), disc(86, 18.6, 1.7, "#FBEBD0"),
                p("M-17 11C-4 6 6 -8 16 -21C27 -37 73 -37 84 -21C94 -8 104 6 117 11C104 19 82 16.5 50 16.5S-4 19 -17 11Z", "#46506E", { f2: "#232A40", s: "#E4B54A", w: 2.6 }),
                line("M-3 10.4C10 4 18 -8 26 -17M103 10.4C90 4 82 -8 74 -17", "#6D79A0", 1.5, { o: 0.75 }),
                // the skull and its bones
                line("M36 -14L64 3M64 -14L36 3", "#F6F0DF", 3.4),
                disc(35.4, -15.6, 2.1, "#F6F0DF"), disc(64.6, -15.6, 2.1, "#F6F0DF"), disc(35.4, 4.6, 2.1, "#F6F0DF"), disc(64.6, 4.6, 2.1, "#F6F0DF"),
                p("M50 -19.5C58 -19.5 61.4 -14 60.4 -8.4Q60 -5 56 -4V-0.6Q50 2 44 -0.6V-4Q40 -5 39.6 -8.4C38.6 -14 42 -19.5 50 -19.5Z", "#FFFAEC", { f2: "#E2D8BF", s: "#232A40", w: 1.3 }),
                disc(46, -9.6, 2.3, "#232A40"), disc(54, -9.6, 2.3, "#232A40"), line("M48 -3V-0.6M52 -3V-0.6", "#232A40", 1)]
    },
    // a wide felt hat and its great white plume
    duelist: {
        back: [p("M70 -10C82 -36 108 -44 124 -28C134 -16 128 -2 116 4C119 -6 114 -12 106 -11C96 -10 88 -2 78 4Z", "#FFFFFF", { f2: "#D9DEEA", s: "#9BA4B8", w: 1.2 }),
               line("M78 -3C88 -20 104 -29 120 -20M92 -17L90 -26M102 -22L103 -31M112 -22.6L117 -29M117 -18L125 -17", "#A9B2C6", 1.2)],
        front: [p("M20 4C18 -20 28 -27 41 -24Q50 -19.5 59 -24C72 -27 82 -20 80 4Z", "#A23A5E", { f2: "#762543", s: "#4C1429", w: 1.3 }),
                line("M41 -20Q45 -12 44 -4M31 -18Q28 -11 28 -5", "#D26C8E", 1.5, { o: 0.65 }),
                p("M19.6 -3Q50 6 80.4 -3V6H19.6Z", "#F1E4C6", { f2: "#CDB98C", s: "#4C1429", w: 0.8 }),
                p("M-20 4C-8 8 4 1 20 1.5Q50 6 80 1.5C96 1 108 6 120 -4C116 14 92 19 50 19S-14 18 -20 4Z", "#B4446B", { f2: "#7F2A4A", s: "#4C1429", w: 1.3 }),
                line("M-13 8.6C8 15 28 15.6 50 15.6S96 15 113 4", "#DD7C9C", 1.3, { o: 0.7 }),
                box(66, -4.4, 10, 9, 2, "transparent", { s: "#E8BC52", w: 2.2 })]
    },
    // a lacquered helmet: its crest, its bowl and the plates that guard the neck
    samurai: {
        back: [p("M10 6C-4 14 -12 26 -17 42Q-6 47 8 46V20ZM90 6C104 14 112 26 117 42Q106 47 92 46V20Z", "#B53343", { f2: "#7C1D2B", s: "#470D17", w: 1.3 }),
               line("M-6 24.6Q2 27.6 8 27.4M-12 33.6Q-1 37.4 8 37M106 24.6Q98 27.6 92 27.4M112 33.6Q101 37.4 92 37", "#F0C05A", 1.5)],
        front: [p("M5 20C5 -12 24 -25 50 -25S95 -12 95 20Q50 7 5 20Z", "#3A4058", { f2: "#1E2233", s: "#10131F", w: 1.3 }),
                line("M50 -24V8M33 -21.6Q26 -8 26 10M67 -21.6Q74 -8 74 10M18 -12Q12 0 13 14M82 -12Q88 0 87 14", "#636B8C", 1.4, { o: 0.8 }),
                p("M-3 27Q0 15 12 11Q50 -1 88 11Q100 15 103 27Q50 7 -3 27Z", "#C63C4D", { f2: "#8A2231", s: "#470D17", w: 1.2 }),
                line("M3 21.6Q50 4.6 97 21.6", "#F0C05A", 1.4),
                p("M46 2C30 -4 20 -20 24 -45C29 -27 38 -16 50 -13C62 -16 71 -27 76 -45C80 -20 70 -4 54 2Z", "#FFDC7A", { f2: "#D79A2B", s: "#80560F", w: 1.2 }),
                disc(50, -3.4, 5.6, "#C63C4D", { f2: "#8A2231", s: "#80560F", w: 1.3 }), disc(48.4, -5.2, 1.5, "#F0A0AA")]
    },
    // a padded boxing helmet, open on the face, its strap under the chin
    boxer: {
        back: [],
        front: [line("M7 58Q12 77 34 77.6H66Q88 77 93 58", "#12583A", 3.6), box(43, 74.6, 14, 6.2, 2.4, "#FFFFFF", { f2: "#D5DEEE", s: "#0C4227", w: 1 }),
                p("M50 -8C80 -8 101 3 101 30V53Q101 64 92.6 64Q86.6 64 86.6 56V44A22 22 0 0 0 65 20.4H35A22 22 0 0 0 13.4 44V56Q13.4 64 7.4 64Q-1 64 -1 53V30C-1 3 20 -8 50 -8Z", "#3DBB78", { f2: "#177044", s: "#0C4227", w: 1.4 }),
                line("M31 -5.4Q24 4 24 20.6M69 -5.4Q76 4 76 20.6", "#0C4227", 1.3, { o: 0.7 }),
                p("M27 2.6Q50 -4 73 2.6Q76.6 10 73 17.6Q50 13.6 27 17.6Q23.4 10 27 2.6Z", "#FFFFFF", { f2: "#D5DEEE", s: "#0C4227", w: 1.1 }),
                p("M50 1.6L52.3 6L57.2 6.7L53.7 10.1L54.5 15L50 12.7L45.5 15L46.3 10.1L42.8 6.7L47.7 6Z", "#F2B632"),
                box(1.4, 33, 9, 23, 4, "#FFFFFF", { f2: "#D5DEEE", s: "#0C4227", w: 1 }), box(89.6, 33, 9, 23, 4, "#FFFFFF", { f2: "#D5DEEE", s: "#0C4227", w: 1 }),
                line("M8 21Q12 9 20 3", "#B4F0CF", 2.2, { o: 0.85 })]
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

var outfits = {
    // crossed night cloth, a mint sash, bound shins
    ninja: {
        arm: { c: "#4A4590", cuff: "#5FDCC0" },
        leg: { c: "#403B80", to: 0.8, hem: "#5FDCC0", shoe: "#24214A", sole: "#15132E", low: true },
        body: [
            p(tunic(44), "#524D9C", { f2: "#332F63" }),
            line("M22 66L56 87M78 66L44 87", "#8E89DC", 1.7), line("M25.6 66L59 86M74.4 66L41 86", "#24214A", 1.1),
            p("M9 77Q50 85.4 91 77Q87 83 81 85.4Q50 91 19 85.4Q13 83 9 77Z", "#5FDCC0", { f2: "#2FA88F", s: "#1C6F60", w: 0.9 }),
            line("M15 81Q50 88 85 81", "#1C6F60", 0.9, { o: 0.7 })
        ],
        front: [p("M66 86L62 96.5L68.4 95L70 87ZM70 86L75 95.6L79.6 92.4L74 85Z", "#4CC9AD", { f2: "#25917B", s: "#1C6F60", w: 0.8 }), box(65.4, 81.4, 9, 7.4, 3, "#7CEBD2", { f2: "#34AF96", s: "#1C6F60", w: 0.9 })]
    },
    // an open coat with gold braid, a striped shirt, a big buckle and boots
    pirate: {
        arm: { c: "#1F7480", cuff: "#E4B54A" },
        leg: { c: "#E9DFC8", to: 0.5, shoe: "#5B3A22", sole: "#2E1B0E" },
        body: [
            p("M25 60H75V86.8H25Z", "#FBF6E8", { f2: "#E2D9C3" }),
            line("M25 73.4Q50 75.4 75 73.4M25 78Q50 80 75 78M25 82.6Q50 84.6 75 82.6", "#33507F", 2),
            p("M4.6 44V62.2C4.4 74 3 84 1 91.6Q14 95 28 92Q34 82 33 66Q14 58 4.6 44ZM95.4 44V62.2C95.6 74 97 84 99 91.6Q86 95 72 92Q66 82 67 66Q86 58 95.4 44Z", "#268592", { f2: "#15525C", s: "#0C333A", w: 1.1 }),
            line("M33 68Q33.6 82 28 91M67 68Q66.4 82 72 91", "#E4B54A", 2),
            disc(24.6, 76, 1.6, "#F6D070"), disc(23.4, 82.4, 1.6, "#F6D070"), disc(75.4, 76, 1.6, "#F6D070"), disc(76.6, 82.4, 1.6, "#F6D070"),
            line("M7.6 80.6Q13 82.6 18 82M92.4 80.6Q87 82.6 82 82", "#0C333A", 1.2),
            p("M32 82.6Q50 85.4 68 82.6L70 89.4Q50 92 30 89.4Z", "#4A2E1B", { s: "#26160B", w: 0.8 }),
            box(43.6, 81.8, 12.8, 9.4, 2, "#4A2E1B", { s: "#F2C552", w: 2.2 })
        ]
    },
    // a short cape, a lace collar, a sword belt and a rapier
    duelist: {
        arm: { c: "#F6F1E4", cuff: "#A23A5E" },
        leg: { c: "#3C3550", to: 0.45, shoe: "#6B4227", sole: "#352012" },
        back: [line("M100 60L-18 94", "#5E3B24", 5.4), line("M100 60L-18 94", "#8A5A38", 3), line("M-11 92L-18 94", "#E8BC52", 5.4),
               line("M103 59L117 55", "#4B3A33", 4.4), disc(119.6, 54.2, 3, "#FFD978", { s: "#8F6518", w: 1 }),
               p("M99 50Q109 52 107.4 67Q100 65 99 50Z", "#F0C75E", { f2: "#B98526", s: "#7D5814", w: 1 }), line("M106 62Q117 65 119 56", "#E8BC52", 1.9),
               p("M8 44C-6 56 -10 74 -9 88Q6 94 24 88V50Z", "#A23A5E", { f2: "#6B213D", s: "#4C1429", w: 1.2 }), line("M-1 62Q-4 76 -2 88M6 66V89", "#D26C8E", 1.3, { o: 0.6 })],
        body: [
            p(tunic(46), "#5A5178", { f2: "#383150" }),
            line("M50 76V86.6", "#8C83AE", 1.2), disc(50, 81, 1.1, "#F0C75E"), disc(50, 85, 1.1, "#F0C75E"),
            line("M80 66L21 86", "#8A5A38", 5), line("M81 63.6L20 84M79 68.4L24 87", "#E8BC52", 0.9),
            p("M20 66Q22 75 29 73.6Q33 80 39 75.6Q45 81 50 76Q55 81 61 75.6Q67 80 71 73.6Q78 75 80 66Z", "#FFFFFF", { f2: "#E4E0D4", s: "#B9B3A2", w: 1 })
        ]
    },
    // laced plates, broad shoulder guards, a skirt of plates, one sabre on the back
    samurai: {
        arm: { c: "#2B3046", cuff: "#F0C05A" },
        leg: { c: "#2B3046", to: 0.7, hem: "#C63C4D", shoe: "#D8C08A", sole: "#7C6231", low: true },
        back: [line("M-2 62L112 93", "#10131F", 6.4), line("M-2 62L112 93", "#434B69", 4), line("M106 91.4L112 93", "#F0C05A", 5.4),
               line("M-24 56L-8 60.4", "#D9C9A2", 5.6), line("M-21.6 54.8L-19.6 59.2M-16.4 56.2L-14.4 60.6M-11.2 57.6L-9.2 62", "#2B3046", 1.4), line("M-3.4 56.4L-6 66.2", "#F0C05A", 3.2)],
        body: [
            p(tunic(44), "#3A4058", { f2: "#1E2233" }),
            line("M12 72.4Q50 80 88 72.4M16 78.4Q50 85.4 84 78.4", "#C63C4D", 2.6),
            line("M26 72V84M38 74V86M50 75V87M62 74V86M74 72V84", "#F0C05A", 1.1, { o: 0.85 }),
            p("M14 82Q24 85 33 85.6L32 94Q21 93.4 11 90.6ZM35 85.8Q50 87 65 85.8L66 94.4Q50 95.6 34 94.4ZM67 85.6Q76 85 86 82L89 90.6Q79 93.4 68 94Z", "#C63C4D", { f2: "#8A2231", s: "#470D17", w: 1 }),
            line("M13 88.4Q22 91 31.6 91.6M35 92Q50 93 65 92M68.4 91.6Q78 91 87 88.4", "#F0C05A", 1.1)
        ],
        front: [p("M-7 45Q3 40 11 42V67Q2 70 -9 68Z M107 45Q97 40 89 42V67Q98 70 109 68Z", "#C63C4D", { f2: "#8A2231", s: "#470D17", w: 1.2 }),
                line("M-7.4 52Q2 49 11 50M-8 60Q2 57.6 11 58.6M107.4 52Q98 49 89 50M108 60Q98 57.6 89 58.6", "#F0C05A", 1.3)]
    },
    // the champion: big round gloves, satin shorts and the golden belt
    boxer: {
        arm: { c: "#E5394B" },
        leg: { c: "#33AD6C", to: 0.5, hem: "#FFFFFF", shoe: "#F4F6FB", sole: "#E5394B" },
        body: [
            p("M6.6 71Q50 82 93.4 71Q89 86.8 70.7 88.4H29.3Q11 86.8 6.6 71Z", "#33AD6C", { f2: "#177044" }),
            p("M6 69Q50 82 94 69L91.6 78Q50 89.6 8.4 78Z", "#33283F", { s: "#150F1D", w: 1 }),
            box(17, 73.6, 11, 8.4, 2, "#F7CE62", { f2: "#CB8D22", s: "#7D5410", w: 1 }), box(72, 73.6, 11, 8.4, 2, "#F7CE62", { f2: "#CB8D22", s: "#7D5410", w: 1 })
        ],
        front: [p("M50 73.4L62.4 75.4L66 83.4L61 91L50 94.6L39 91L34 83.4L37.6 75.4Z", "#FFDF80", { f2: "#D49526", s: "#7D5410", w: 1.3 }),
                disc(50, 84.6, 5.4, "#E5394B", { s: "#7D5410", w: 1 }), disc(48.4, 82.8, 1.4, "#FFB3BA"),
                // the gloves, their cuff and thumb
                p("M7 57Q11 62 8 68L1 70L-3 56Z M93 57Q89 62 92 68L99 70L103 56Z", "#FFFFFF", { s: "#A9B2C6", w: 1 }),
                p("M2 54C6 60 6 68 1 73C-6 80 -20 78 -22 66C-24 53 -10 45 2 54ZM98 54C94 60 94 68 99 73C106 80 120 78 122 66C124 53 110 45 98 54Z", "#F2505F", { f2: "#B51F33", s: "#6C0F1D", w: 1.3 }),
                line("M-3 60Q-9 57.6 -11 63Q-11 67.6 -5 68M103 60Q109 57.6 111 63Q111 67.6 105 68", "#6C0F1D", 1.3), line("M-18 62Q-16 56 -10.6 54.4M118 62Q116 56 110.6 54.4", "#FFB3BA", 1.8, { o: 0.85 })]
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
