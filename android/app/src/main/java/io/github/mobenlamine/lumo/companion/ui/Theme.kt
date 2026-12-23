package io.github.mobenlamine.lumo.companion.ui

import android.os.Build
import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.ColorScheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Shapes
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.dynamicDarkColorScheme
import androidx.compose.material3.dynamicLightColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.Font
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import io.github.mobenlamine.lumo.companion.LookSide
import io.github.mobenlamine.lumo.companion.Prefs
import io.github.mobenlamine.lumo.companion.R

/** Is it dark now, by the theme chosen in Settings? */
@Composable
fun isDark(): Boolean {
    val theme by Prefs.theme.collectAsStateWithLifecycle()
    return when (theme) {
        Prefs.Theme.Dark -> true
        Prefs.Theme.Light -> false
        Prefs.Theme.System -> isSystemInDarkTheme()
    }
}

/** [onDark] hears whether the theme is dark, now and at each change of theme. */
@Composable
fun LumoTheme(onDark: (Boolean) -> Unit = {}, content: @Composable () -> Unit) {
    val choice by Prefs.look.collectAsStateWithLifecycle()
    val computers by Prefs.computerLook.collectAsStateWithLifecycle()
    val dynamic by Prefs.dynamicColor.collectAsStateWithLifecycle()
    val dark = isDark()
    val context = LocalContext.current
    val material = if (dynamic && Build.VERSION.SDK_INT >= 31) {
        if (dark) dynamicDarkColorScheme(context) else dynamicLightColorScheme(context)
    } else null
    val accent = material?.primary
    val language = LocalConfiguration.current.locales[0].language
    val skin = remember(choice, computers, dark, accent, language) {
        val side = Prefs.wornLook().side(dark)
        Skin(side, accent, fontsOf(side, language))
    }
    // Palette is read while composing, so it is set before the content.
    if (Palette.skin !== skin) Palette.skin = skin
    LaunchedEffect(skin) { onDark(dark) }
    MaterialTheme(colorScheme = scheme(skin, dark), shapes = shapes(skin), typography = typography(skin.fonts.body), content = content)
}

private fun scheme(s: Skin, dark: Boolean): ColorScheme = (if (dark) darkColorScheme() else lightColorScheme()).copy(
    primary = s.accent,
    onPrimary = s.onAccent,
    secondary = s.good,
    onSecondary = s.onAllow,
    background = s.bg,
    onBackground = s.text,
    surface = s.card,
    onSurface = s.text,
    surfaceVariant = s.control,
    onSurfaceVariant = s.dim,
    surfaceContainerLow = s.card,
    surfaceContainer = s.card,
    surfaceContainerHigh = s.card,
    surfaceContainerHighest = s.control,
    outline = s.line,
    outlineVariant = s.line,
    error = s.bad,
)

private fun shapes(s: Skin): Shapes = Shapes(
    extraSmall = s.inner(8),
    small = s.inner(10),
    medium = s.inner(14),
    large = s.inner(20),
    extraLarge = RoundedCornerShape(if (s.side.radius < 10) s.side.radius.dp else 28.dp),
)

private fun typography(f: FontFamily): Typography {
    val t = Typography()
    if (f == FontFamily.Default) return t
    return Typography(
        displayLarge = t.displayLarge.copy(fontFamily = f), displayMedium = t.displayMedium.copy(fontFamily = f), displaySmall = t.displaySmall.copy(fontFamily = f),
        headlineLarge = t.headlineLarge.copy(fontFamily = f), headlineMedium = t.headlineMedium.copy(fontFamily = f), headlineSmall = t.headlineSmall.copy(fontFamily = f),
        titleLarge = t.titleLarge.copy(fontFamily = f), titleMedium = t.titleMedium.copy(fontFamily = f), titleSmall = t.titleSmall.copy(fontFamily = f),
        bodyLarge = t.bodyLarge.copy(fontFamily = f), bodyMedium = t.bodyMedium.copy(fontFamily = f), bodySmall = t.bodySmall.copy(fontFamily = f),
        labelLarge = t.labelLarge.copy(fontFamily = f), labelMedium = t.labelMedium.copy(fontFamily = f), labelSmall = t.labelSmall.copy(fontFamily = f),
    )
}

private fun family(regular: Int, bold: Int) = FontFamily(Font(regular, FontWeight.Normal), Font(bold, FontWeight.Bold))

/** The theme's fonts, which the app carries; in Arabic, and for a font it doesn't have, the phone's own. */
internal fun fontsOf(side: LookSide, language: String): LookFonts {
    if (language in setOf("ar", "fa", "ur")) return LookFonts()
    fun named(name: String): FontFamily? = when (name) {
        "Bricolage Grotesque" -> family(R.font.bricolage_grotesque_regular, R.font.bricolage_grotesque_bold)
        "Readex Pro" -> family(R.font.readex_pro_regular, R.font.readex_pro_bold)
        "Reem Kufi" -> family(R.font.reem_kufi_bold, R.font.reem_kufi_bold)
        "Sometype Mono" -> family(R.font.sometype_mono_regular, R.font.sometype_mono_bold)
        // It has one weight; a made-up bold would blur its pixels.
        "Jersey 15" -> family(R.font.jersey15_regular, R.font.jersey15_regular)
        "Inter" -> family(R.font.inter_regular, R.font.inter_bold)
        "Figtree" -> family(R.font.figtree_regular, R.font.figtree_bold)
        "Overpass" -> family(R.font.overpass_regular, R.font.overpass_bold)
        "Archivo" -> family(R.font.archivo_regular, R.font.archivo_bold)
        "Instrument Sans" -> family(R.font.instrument_sans_regular, R.font.instrument_sans_bold)
        else -> null
    }
    val body = named(side.font) ?: FontFamily.Default
    return LookFonts(body, named(side.headFont) ?: body, if (side.mono == "Sometype Mono") named(side.mono)!! else FontFamily.Monospace)
}
