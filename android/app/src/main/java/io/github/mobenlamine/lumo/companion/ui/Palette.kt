package io.github.mobenlamine.lumo.companion.ui

import androidx.compose.foundation.shape.CutCornerShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Outline
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.Shape
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.LayoutDirection
import androidx.compose.ui.unit.dp
import io.github.mobenlamine.lumo.companion.LookSide
import io.github.mobenlamine.lumo.companion.Looks
import io.github.mobenlamine.lumo.companion.Tint

// Nothing of Android in this file nor in LookUi.kt: they also draw on a computer.

/** A theme's letters: its text, its titles, its code. */
data class LookFonts(
    val body: FontFamily = FontFamily.Default,
    val head: FontFamily = FontFamily.Default,
    val mono: FontFamily = FontFamily.Monospace,
)

internal fun Color.argb(): Long = toArgb().toLong() and 0xFFFFFFFF

/** This colour, pushed until it reads on [ground]. */
internal fun Color.on(ground: Color): Color = Color(Tint.readable(argb(), listOf(ground.argb())))

/** One version of a theme, ready to draw. [accent] is Material You's, when it is on. */
class Skin(raw: LookSide, accent: Color? = null, val fonts: LookFonts = LookFonts()) {
    val side: LookSide = raw.let { if (accent == null) it else it.copy(accent = accent.argb()) }.onScreen()
    val dark = Tint.luminance(side.bg) < 0.25
    val bg = Color(side.bg)
    val bg2 = Color(side.bg2)
    val card = Color(side.card)
    val control = Color(side.control)
    val line = Color(side.line)
    val text = Color(side.text)
    val dim = Color(side.dim)
    val faint = Color(side.faint)
    val accent = Color(side.accent)
    val onAccent = Color(Tint.on(side.accent))
    /** The accent as the theme has it, for what is filled with it; [accent] is the one that writes. */
    val fill = accent ?: Color(Tint.over(raw.accent, side.bg))
    val onFill = Color(Tint.on(fill.argb()))
    val good = Color(side.good)
    val warn = Color(side.warn)
    val bad = Color(side.bad)
    val info = Color(side.info)
    val shell = Color(side.shell)
    val onShell = Color(Tint.on(side.shell))

    val console get() = side.frame == "console"
    val mosaic get() = side.frame == "mosaic"
    /** The bar that floats like glass: a panel that keeps the plain rail. */
    val glass get() = side.frame == "panel" && side.nav == "rail"

    /** Allow is the theme's own colour on a panel, green elsewhere. */
    val allow = if (side.frame == "panel") fill else good
    val onAllow = Color(Tint.on(allow.argb()))

    val cardShape: Shape = if (console) PixelShape(3.dp) else RoundedCornerShape(side.radius.dp)
    val buttonShape: Shape = when {
        console -> PixelShape(3.dp)
        mosaic -> CutCornerShape(8.dp)
        side.buttons == "round" -> RoundedCornerShape(50)
        side.buttons == "soft" -> RoundedCornerShape(side.radius.coerceIn(4, 12).dp)
        else -> RoundedCornerShape(side.radius.coerceAtMost(4).dp)
    }
    /** What sits in a card, or a small label: never rounder than the card. */
    fun inner(most: Int) = RoundedCornerShape(minOf(most, side.radius).dp)
    val chipShape: Shape = if (side.buttons == "round") RoundedCornerShape(50) else inner(8)
    /** Between two cards. */
    val gap: Dp = if (mosaic) 6.dp else 12.dp

    fun tone(status: String) = Color(side.tone(status))

    fun status(status: String): Color = when (status) {
        "working" -> info
        "waiting" -> warn
        "done" -> good
        "error" -> bad
        else -> dim
    }
}

/** A rectangle with one square step at each corner, like a sprite. */
class PixelShape(private val step: Dp) : Shape {
    override fun createOutline(size: Size, layoutDirection: LayoutDirection, density: Density): Outline {
        val s = with(density) { step.toPx() }.coerceAtMost(size.minDimension / 4)
        val w = size.width
        val h = size.height
        return Outline.Generic(Path().apply {
            moveTo(s, 0f)
            lineTo(w - s, 0f); lineTo(w - s, s); lineTo(w, s)
            lineTo(w, h - s); lineTo(w - s, h - s); lineTo(w - s, h)
            lineTo(s, h); lineTo(s, h - s); lineTo(0f, h - s)
            lineTo(0f, s); lineTo(s, s)
            close()
        })
    }
}

/** The theme the app wears now: the computer's or one of its own, dark or light (see [LumoTheme]). */
object Palette {
    internal var skin by mutableStateOf(Skin(Looks.classic.dark))
    internal val dark get() = skin.dark

    val night get() = skin.bg
    val card get() = skin.card
    val cardHigh get() = skin.control
    val line get() = skin.line
    val text get() = skin.text
    val dim get() = skin.dim
    val faint get() = skin.faint
    val accent get() = skin.accent
    val good get() = skin.good
    val bad get() = skin.bad
    val warn get() = skin.warn
    val info get() = skin.info
    /** The Allow button, and the text on it. */
    val allow get() = skin.allow
    val onAllow get() = skin.onAllow
    val button get() = skin.buttonShape
    val head get() = skin.fonts.head
    val mono get() = skin.fonts.mono

    fun status(status: String): Color = skin.status(status)

    /** A card's colour for this status, in a theme that tints its cards. */
    fun tone(status: String): Color = skin.tone(status)

    fun mood(mood: String): Color = when (mood) {
        "alert" -> warn
        "happy" -> good
        "sad" -> bad
        "waiting" -> accent
        else -> info
    }

    /** An agent's own colour, made to read on [ground]. */
    fun parse(hex: String, fallback: Color = accent, ground: Color = card): Color =
        (Tint.parse(hex)?.let { Color(it) } ?: fallback).on(ground)
}
