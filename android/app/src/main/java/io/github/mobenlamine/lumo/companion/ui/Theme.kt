package io.github.mobenlamine.lumo.companion.ui

import android.os.Build
import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.dynamicDarkColorScheme
import androidx.compose.material3.dynamicLightColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.SideEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import io.github.mobenlamine.lumo.companion.Prefs

/**
 * Lumo's own colors, the island's: a dark night (or a light day), Claude's
 * terracotta, and the status lights. They follow the theme chosen in Settings.
 */
object Palette {
    internal var dark by mutableStateOf(true)
    internal var dynamicAccent by mutableStateOf<Color?>(null)

    val night get() = if (dark) Color(0xFF0E0E13) else Color(0xFFF6F4F1)
    val card get() = if (dark) Color(0xFF1A1A21) else Color(0xFFFFFFFF)
    val cardHigh get() = if (dark) Color(0xFF23232C) else Color(0xFFEDEAE6)
    val line get() = if (dark) Color(0xFF2C2C36) else Color(0xFFDDD8D2)
    val text get() = if (dark) Color(0xFFF3F3F7) else Color(0xFF1B1B22)
    val dim get() = if (dark) Color(0xFF9C9CAA) else Color(0xFF5F5F6E)
    val faint get() = if (dark) Color(0xFF5E5E6C) else Color(0xFF8E8E9C)
    val accent get() = dynamicAccent ?: if (dark) Color(0xFFD97757) else Color(0xFFC0613F)
    val glow get() = if (dark) Color(0xFF8FE3FF) else Color(0xFF2B9BC4)
    val good get() = if (dark) Color(0xFF3DD68C) else Color(0xFF13894F)
    val bad get() = if (dark) Color(0xFFFF6B6B) else Color(0xFFD03434)
    val warn get() = if (dark) Color(0xFFF5C451) else Color(0xFFA66F00)
    val info get() = if (dark) Color(0xFF7DD3FC) else Color(0xFF0B79B0)
    /** Text on a [good] button. */
    val onGood get() = if (dark) Color(0xFF06210F) else Color.White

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

/** [onDark] hears whether the theme is dark, now and at each change. */
@Composable
fun LumoTheme(onDark: (Boolean) -> Unit = {}, content: @Composable () -> Unit) {
    val theme by Prefs.theme.collectAsStateWithLifecycle()
    val dynamic by Prefs.dynamicColor.collectAsStateWithLifecycle()
    val dark = when (theme) {
        Prefs.Theme.Dark -> true
        Prefs.Theme.Light -> false
        Prefs.Theme.System -> isSystemInDarkTheme()
    }
    LaunchedEffect(dark) { onDark(dark) }
    val context = LocalContext.current
    val material = if (dynamic && Build.VERSION.SDK_INT >= 31) {
        if (dark) dynamicDarkColorScheme(context) else dynamicLightColorScheme(context)
    } else null
    SideEffect {
        Palette.dark = dark
        Palette.dynamicAccent = material?.primary
    }
    val scheme = if (dark) darkColorScheme(
        primary = material?.primary ?: Color(0xFFD97757),
        onPrimary = material?.onPrimary ?: Color.White,
        secondary = Color(0xFF3DD68C),
        onSecondary = Color(0xFF06210F),
        background = Color(0xFF0E0E13),
        onBackground = Color(0xFFF3F3F7),
        surface = Color(0xFF1A1A21),
        onSurface = Color(0xFFF3F3F7),
        surfaceVariant = Color(0xFF23232C),
        onSurfaceVariant = Color(0xFF9C9CAA),
        surfaceContainer = Color(0xFF1A1A21),
        surfaceContainerHigh = Color(0xFF23232C),
        surfaceContainerHighest = Color(0xFF23232C),
        outline = Color(0xFF2C2C36),
        outlineVariant = Color(0xFF2C2C36),
        error = Color(0xFFFF6B6B),
    ) else lightColorScheme(
        primary = material?.primary ?: Color(0xFFC0613F),
        onPrimary = material?.onPrimary ?: Color.White,
        secondary = Color(0xFF13894F),
        onSecondary = Color.White,
        background = Color(0xFFF6F4F1),
        onBackground = Color(0xFF1B1B22),
        surface = Color(0xFFFFFFFF),
        onSurface = Color(0xFF1B1B22),
        surfaceVariant = Color(0xFFEDEAE6),
        onSurfaceVariant = Color(0xFF5F5F6E),
        surfaceContainer = Color(0xFFFFFFFF),
        surfaceContainerHigh = Color(0xFFEDEAE6),
        surfaceContainerHighest = Color(0xFFEDEAE6),
        outline = Color(0xFFDDD8D2),
        outlineVariant = Color(0xFFDDD8D2),
        error = Color(0xFFD03434),
    )
    // Palette is read during composition, so set it before the content too (SideEffect runs after).
    Palette.dark = dark
    Palette.dynamicAccent = material?.primary
    MaterialTheme(colorScheme = scheme, content = content)
}
