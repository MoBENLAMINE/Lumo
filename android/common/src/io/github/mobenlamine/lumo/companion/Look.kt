package io.github.mobenlamine.lumo.companion

import org.json.JSONArray
import org.json.JSONObject
import kotlin.math.max
import kotlin.math.min
import kotlin.math.pow
import kotlin.math.roundToInt

/** One theme, in its dark and its light version. The phone and the watch share it. */
data class Look(val id: String, val dark: LookSide, val light: LookSide) {
    fun side(dark: Boolean) = if (dark) this.dark else light

    fun toJson(): JSONObject = JSONObject().put("id", id).put("dark", dark.toJson()).put("light", light.toJson())

    companion object {
        /**
         * The computer's theme, as /v1/state sends it. Nothing, or something that is
         * no theme, is Classic; a choice that is missing or wrong is the preset's.
         */
        fun parse(o: JSONObject?): Look {
            if (o == null) return Looks.classic
            val base = Looks.preset(o.optString("id"))
            return Look(base.id, LookSide.parse(o.optJSONObject("dark"), base.dark), LookSide.parse(o.optJSONObject("light"), base.light))
        }

        fun parse(json: String?): Look = parse(json?.let { runCatching { JSONObject(it) }.getOrNull() })
    }
}

/** A theme's colours (0xAARRGGBB) and shapes. */
data class LookSide(
    val bg: Long, val bg2: Long, val card: Long, val control: Long, val line: Long,
    val text: Long, val dim: Long, val faint: Long, val accent: Long,
    val good: Long, val warn: Long, val bad: Long, val info: Long, val shell: Long,
    /** A card's colour while its session works, is done, waits, failed or idles. */
    val tones: List<Long>,
    /** A card's corner and border, in dp. */
    val radius: Int, val buttons: String, val outline: Int,
    val frame: String, val nav: String, val toned: Boolean,
    val pattern: String, val font: String, val headFont: String, val mono: String,
) {
    /**
     * The same, ready to draw: see-through colours laid on the background, and
     * every colour that writes words pushed until it reads (4.5) on it and on a card.
     */
    fun onScreen(): LookSide {
        val ground = bg or 0xFF000000
        val low = Tint.over(bg2, ground)
        val top = Tint.over(card, ground)
        val under = listOf(ground, low, top)
        fun reads(c: Long) = Tint.readable(Tint.over(c, ground), under)
        val ink = reads(text)
        val soft = reads(dim)
        return copy(
            bg = ground, bg2 = low, card = top, control = Tint.over(control, ground), line = Tint.over(line, ground), text = ink,
            dim = soft, faint = reads(faint), accent = reads(accent), good = reads(good), warn = reads(warn), bad = reads(bad),
            info = reads(info), shell = Tint.over(shell, ground),
            // A tone too close to the words on it goes back toward the card.
            tones = tones.map { t ->
                val tone = Tint.over(t, ground)
                (0..10).map { Tint.mix(tone, top, it / 10f) }
                    .firstOrNull { Tint.contrast(ink, it) >= 4.5 && Tint.contrast(soft, it) >= 4.5 } ?: top
            },
        )
    }

    /** A card's colour for a session's status. */
    fun tone(status: String): Long = if (!toned) card else tones[
        when (status) {
            "working" -> 0
            "done" -> 1
            "waiting" -> 2
            "error" -> 3
            else -> 4
        }
    ]

    fun toJson(): JSONObject = JSONObject()
        .put("bg", Tint.hex(bg)).put("bg2", Tint.hex(bg2)).put("card", Tint.hex(card)).put("control", Tint.hex(control))
        .put("line", Tint.hex(line)).put("text", Tint.hex(text)).put("dim", Tint.hex(dim)).put("faint", Tint.hex(faint))
        .put("accent", Tint.hex(accent)).put("good", Tint.hex(good)).put("warn", Tint.hex(warn)).put("bad", Tint.hex(bad))
        .put("info", Tint.hex(info)).put("shell", Tint.hex(shell)).put("tones", JSONArray(tones.map(Tint::hex)))
        .put("radius", radius).put("buttons", buttons).put("outline", outline).put("frame", frame).put("nav", nav).put("toned", toned)
        .put("pattern", pattern).put("font", font).put("headFont", headFont).put("mono", mono)

    companion object {
        val buttonKinds = setOf("round", "soft", "square")
        val frames = setOf("notch", "panel", "mosaic", "console")
        val navs = setOf("rail", "words", "stars", "tabs", "side", "dock", "line", "keys", "orbit")

        fun parse(o: JSONObject?, base: LookSide): LookSide {
            if (o == null) return base
            fun color(key: String, or: Long) = Tint.parse(o.opt(key)) ?: or
            fun number(key: String, or: Int, most: Int) =
                (o.opt(key) as? Number)?.toDouble()?.takeIf { it.isFinite() }?.roundToInt()?.coerceIn(0, most) ?: or
            fun word(key: String, or: String, known: Set<String>) = (o.opt(key) as? String)?.takeIf { it in known } ?: or
            fun name(key: String, or: String) = (o.opt(key) as? String)?.take(80) ?: or
            val tones = o.optJSONArray("tones")?.let { a -> (0 until min(5, a.length())).mapNotNull { Tint.parse(a.opt(it)) } }
            val bg = color("bg", base.bg)
            val dim = color("dim", base.dim)
            return LookSide(
                bg = bg, bg2 = color("bg2", base.bg2), card = color("card", base.card), control = color("control", base.control),
                line = color("line", base.line), text = color("text", base.text), dim = dim,
                faint = color("faint", Tint.mix(dim, bg, 0.3f)), accent = color("accent", base.accent),
                good = color("good", base.good), warn = color("warn", base.warn), bad = color("bad", base.bad), info = color("info", base.info),
                shell = color("shell", base.shell), tones = tones?.takeIf { it.size == 5 } ?: base.tones,
                radius = number("radius", base.radius, 28), buttons = word("buttons", base.buttons, buttonKinds),
                outline = number("outline", base.outline, 3), frame = word("frame", base.frame, frames), nav = word("nav", base.nav, navs),
                toned = o.opt("toned") as? Boolean ?: base.toned,
                pattern = name("pattern", base.pattern), font = name("font", base.font), headFont = name("headFont", base.headFont),
                mono = name("mono", base.mono),
            )
        }
    }
}

/** Colours as numbers, 0xAARRGGBB: the sums of qml/Themes.js. */
object Tint {
    /** "#RRGGBB" or "#AARRGGBB"; null for anything else. */
    fun parse(v: Any?): Long? {
        val s = v as? String ?: return null
        if (s.length != 7 && s.length != 9 || s[0] != '#' || s.drop(1).any { it.digitToIntOrNull(16) == null }) return null
        val n = s.drop(1).toLong(16)
        return if (s.length == 7) n or 0xFF000000 else n
    }

    fun hex(c: Long): String = "#%08X".format(java.util.Locale.ROOT, c)

    private fun part(c: Long, shift: Int) = ((c shr shift) and 0xFF).toInt()

    /** From [a] to [b], opaque. */
    fun mix(a: Long, b: Long, k: Float): Long {
        fun p(shift: Int) = (part(a, shift) + (part(b, shift) - part(a, shift)) * k).roundToInt().coerceIn(0, 255).toLong() shl shift
        return 0xFF000000 or p(16) or p(8) or p(0)
    }

    /** [a] laid on [b]. */
    fun over(a: Long, b: Long): Long = mix(b, a, part(a, 24) / 255f)

    fun luminance(c: Long): Double {
        fun p(shift: Int): Double {
            val x = part(c, shift) / 255.0
            return if (x <= 0.04045) x / 12.92 else ((x + 0.055) / 1.055).pow(2.4)
        }
        return 0.2126 * p(16) + 0.7152 * p(8) + 0.0722 * p(0)
    }

    fun contrast(a: Long, b: Long): Double {
        val x = luminance(a)
        val y = luminance(b)
        return (max(x, y) + 0.05) / (min(x, y) + 0.05)
    }

    /** What to write on [c]: white when it reads, else black, which then does. */
    fun on(c: Long): Long = if (contrast(WHITE, c) >= 4.5) WHITE else BLACK

    /** The same colour, pushed toward black or white until it reads on every one of [under]. */
    fun readable(c: Long, under: List<Long>, ratio: Double = 4.5): Long {
        fun worst(x: Long) = under.minOf { contrast(x, it) }
        if (worst(c) >= ratio) return c
        val to = if (worst(0xFFFFFFFF) > worst(0xFF000000)) 0xFFFFFFFF else 0xFF000000
        return (1..20).map { mix(c, to, it / 20f) }.firstOrNull { worst(it) >= ratio } ?: to
    }

    private const val WHITE = 0xFFFFFFFF
    private const val BLACK = 0xFF000000
}
