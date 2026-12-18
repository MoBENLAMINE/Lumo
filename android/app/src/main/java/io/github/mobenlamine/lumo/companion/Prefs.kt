package io.github.mobenlamine.lumo.companion

import android.content.Context
import android.content.SharedPreferences
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

/** The app's own settings, as flows the screens follow. */
object Prefs {
    private lateinit var prefs: SharedPreferences

    /** When Allow needs your fingerprint: never, for risky commands, or always. */
    enum class Biometric { Off, Risky, Always }
    enum class Theme { System, Dark, Light }

    private val _biometric = MutableStateFlow(Biometric.Risky)
    val biometric: StateFlow<Biometric> = _biometric.asStateFlow()
    private val _theme = MutableStateFlow(Theme.System)
    val theme: StateFlow<Theme> = _theme.asStateFlow()
    private val _dynamicColor = MutableStateFlow(false)
    val dynamicColor: StateFlow<Boolean> = _dynamicColor.asStateFlow()
    private val _haptics = MutableStateFlow(true)
    val haptics: StateFlow<Boolean> = _haptics.asStateFlow()
    private val _usageAlerts = MutableStateFlow(true)
    val usageAlerts: StateFlow<Boolean> = _usageAlerts.asStateFlow()

    fun init(context: Context) {
        prefs = context.getSharedPreferences("settings", Context.MODE_PRIVATE)
        _biometric.value = runCatching { Biometric.valueOf(prefs.getString("biometric", null)!!) }.getOrDefault(Biometric.Risky)
        _theme.value = runCatching { Theme.valueOf(prefs.getString("theme", null)!!) }.getOrDefault(Theme.System)
        _dynamicColor.value = prefs.getBoolean("dynamicColor", false)
        _haptics.value = prefs.getBoolean("haptics", true)
        _usageAlerts.value = prefs.getBoolean("usageAlerts", true)
    }

    fun setBiometric(v: Biometric) { _biometric.value = v; prefs.edit().putString("biometric", v.name).apply() }
    fun setTheme(v: Theme) { _theme.value = v; prefs.edit().putString("theme", v.name).apply() }
    fun setDynamicColor(v: Boolean) { _dynamicColor.value = v; prefs.edit().putBoolean("dynamicColor", v).apply() }
    fun setHaptics(v: Boolean) { _haptics.value = v; prefs.edit().putBoolean("haptics", v).apply() }
    fun setUsageAlerts(v: Boolean) { _usageAlerts.value = v; prefs.edit().putBoolean("usageAlerts", v).apply() }

    /** Does allowing this request need your fingerprint first? */
    fun needsBiometric(r: Request): Boolean = when (_biometric.value) {
        Biometric.Off -> false
        Biometric.Always -> r.kind == "permission" || r.kind == "plan"
        Biometric.Risky -> r.kind == "permission" && Risk.isRisky(r)
    }
}

/** Commands worth a second look: they delete, publish, or reach outside the project. */
object Risk {
    private val patterns = listOf(
        Regex("""\brm\s+(-\w*[rf]\w*\s+)+"""), Regex("""\brm\s+-\w*\s*/"""), Regex("""\bsudo\b"""),
        Regex("""\bgit\s+push\b"""), Regex("""\bgit\s+reset\s+--hard\b"""), Regex("""\bgit\s+clean\b"""),
        Regex("""--force\b|\s-f\s"""), Regex("""\b(curl|wget)\b[^|]*\|\s*(sh|bash|zsh|pwsh|iex)\b"""),
        Regex("""\bchmod\s+(-R\s+)?777\b"""), Regex("""\b(dd|mkfs\w*|format|diskpart)\b"""),
        Regex("""\bRemove-Item\b.*-Recurse"""), Regex("""\b(npm|pnpm|yarn|cargo|twine|gh)\s+(publish|release)\b"""),
        Regex("""\bdrop\s+(table|database)\b""", RegexOption.IGNORE_CASE), Regex(""">\s*/dev/sd"""),
        Regex("""\bshutdown\b|\breboot\b"""),
    )

    fun isRisky(r: Request): Boolean = when (r.tool) {
        "Bash", "PowerShell" -> patterns.any { it.containsMatchIn(r.detail) }
        "Write", "Edit", "MultiEdit" -> false
        else -> r.tool.startsWith("mcp__") && Regex("delete|remove|send|publish|merge", RegexOption.IGNORE_CASE).containsMatchIn(r.tool)
    }
}
