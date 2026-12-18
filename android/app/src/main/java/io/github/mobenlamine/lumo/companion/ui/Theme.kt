package io.github.mobenlamine.lumo.companion.ui

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

/** Lumo's own colors, the island's: a dark night, Claude's terracotta, and the status lights. */
object Palette {
    val night = Color(0xFF0E0E13)
    val card = Color(0xFF1A1A21)
    val cardHigh = Color(0xFF23232C)
    val line = Color(0xFF2C2C36)
    val text = Color(0xFFF3F3F7)
    val dim = Color(0xFF9C9CAA)
    val faint = Color(0xFF5E5E6C)
    val accent = Color(0xFFD97757)
    val glow = Color(0xFF8FE3FF)
    val good = Color(0xFF3DD68C)
    val bad = Color(0xFFFF6B6B)
    val warn = Color(0xFFF5C451)
    val info = Color(0xFF7DD3FC)

    fun status(status: String): Color = when (status) {
        "working" -> info
        "waiting" -> warn
        "done" -> good
        "error" -> bad
        else -> dim
    }

    fun mood(mood: String): Color = when (mood) {
        "alert" -> warn
        "working" -> info
        "happy" -> good
        "sad" -> bad
        "waiting" -> accent
        else -> glow
    }

    fun parse(hex: String, fallback: Color = accent): Color =
        runCatching { Color(android.graphics.Color.parseColor(hex)) }.getOrDefault(fallback)
}

@Composable
fun LumoTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = darkColorScheme(
            primary = Palette.accent,
            onPrimary = Color.White,
            secondary = Palette.good,
            onSecondary = Color(0xFF06210F),
            background = Palette.night,
            onBackground = Palette.text,
            surface = Palette.card,
            onSurface = Palette.text,
            surfaceVariant = Palette.cardHigh,
            onSurfaceVariant = Palette.dim,
            surfaceContainer = Palette.card,
            surfaceContainerHigh = Palette.cardHigh,
            surfaceContainerHighest = Palette.cardHigh,
            outline = Palette.line,
            outlineVariant = Palette.line,
            error = Palette.bad,
        ),
        content = content,
    )
}
