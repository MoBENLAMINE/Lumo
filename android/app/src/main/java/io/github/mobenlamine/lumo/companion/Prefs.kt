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
    /** The look that is the computer's own; the others are the ids of [Looks]. */
    const val LIKE_COMPUTER = "computer"

    private val _biometric = MutableStateFlow(Biometric.Risky)
    val biometric: StateFlow<Biometric> = _biometric.asStateFlow()
    private val _theme = MutableStateFlow(Theme.System)
    val theme: StateFlow<Theme> = _theme.asStateFlow()
    private val _look = MutableStateFlow(LIKE_COMPUTER)
    val look: StateFlow<String> = _look.asStateFlow()
    /** What the computer wears, as it last said: kept for when it is off. */
    private val _computerLook = MutableStateFlow(Looks.classic)
    val computerLook: StateFlow<Look> = _computerLook.asStateFlow()
    private val _dynamicColor = MutableStateFlow(false)
    val dynamicColor: StateFlow<Boolean> = _dynamicColor.asStateFlow()
    private val _haptics = MutableStateFlow(true)
    val haptics: StateFlow<Boolean> = _haptics.asStateFlow()
    private val _usageAlerts = MutableStateFlow(true)
    val usageAlerts: StateFlow<Boolean> = _usageAlerts.asStateFlow()

    private val _finishedAlerts = MutableStateFlow(true)
    val finishedAlerts: StateFlow<Boolean> = _finishedAlerts.asStateFlow()
    /** Notify only while nobody is at the computer. */
    private val _onlyAway = MutableStateFlow(false)
    val onlyAway: StateFlow<Boolean> = _onlyAway.asStateFlow()
    private val _quiet = MutableStateFlow(Quiet(false, 22 * 60, 7 * 60))
    val quiet: StateFlow<Quiet> = _quiet.asStateFlow()
    /** Projects that never notify. */
    private val _muted = MutableStateFlow<Set<String>>(emptySet())
    val muted: StateFlow<Set<String>> = _muted.asStateFlow()
    /** The work in progress as a Live Update (Android 16). */
    private val _live = MutableStateFlow(true)
    val live: StateFlow<Boolean> = _live.asStateFlow()

    /** Your own quick replies to a session, after the app's. */
    private val _replies = MutableStateFlow<List<String>>(emptyList())
    val replies: StateFlow<List<String>> = _replies.asStateFlow()

    fun init(context: Context) {
        prefs = context.getSharedPreferences("settings", Context.MODE_PRIVATE)
        _biometric.value = runCatching { Biometric.valueOf(prefs.getString("biometric", null)!!) }.getOrDefault(Biometric.Risky)
        _theme.value = runCatching { Theme.valueOf(prefs.getString("theme", null)!!) }.getOrDefault(Theme.System)
        _look.value = prefs.getString("look", null)?.takeIf { id -> Looks.all.any { it.id == id } } ?: LIKE_COMPUTER
        _computerLook.value = Look.parse(prefs.getString("computerLook", null))
        _dynamicColor.value = prefs.getBoolean("dynamicColor", false)
        _haptics.value = prefs.getBoolean("haptics", true)
        _usageAlerts.value = prefs.getBoolean("usageAlerts", true)
        _finishedAlerts.value = prefs.getBoolean("finishedAlerts", true)
        _onlyAway.value = prefs.getBoolean("onlyAway", false)
        _quiet.value = Quiet(prefs.getBoolean("quiet", false), prefs.getInt("quietFrom", 22 * 60), prefs.getInt("quietTo", 7 * 60))
        _muted.value = prefs.getStringSet("muted", null)?.toSet().orEmpty()
        _live.value = prefs.getBoolean("live", true)
        _replies.value = prefs.getString("replies", null)?.lines()?.filter { it.isNotBlank() }.orEmpty()
    }

    fun setBiometric(v: Biometric) { _biometric.value = v; prefs.edit().putString("biometric", v.name).apply() }
    fun setTheme(v: Theme) { _theme.value = v; prefs.edit().putString("theme", v.name).apply() }
    fun setLook(v: String) { _look.value = v; prefs.edit().putString("look", v).apply() }
    fun setComputerLook(v: Look) {
        if (v == _computerLook.value) return
        _computerLook.value = v
        prefs.edit().putString("computerLook", v.toJson().toString()).apply()
    }
    /** The theme in use: the one chosen here, or the computer's. */
    fun wornLook(): Look = if (_look.value == LIKE_COMPUTER) _computerLook.value else Looks.preset(_look.value)
    fun setDynamicColor(v: Boolean) { _dynamicColor.value = v; prefs.edit().putBoolean("dynamicColor", v).apply() }
    fun setHaptics(v: Boolean) { _haptics.value = v; prefs.edit().putBoolean("haptics", v).apply() }
    fun setUsageAlerts(v: Boolean) { _usageAlerts.value = v; prefs.edit().putBoolean("usageAlerts", v).apply() }

    fun setFinishedAlerts(v: Boolean) { _finishedAlerts.value = v; prefs.edit().putBoolean("finishedAlerts", v).apply() }
    fun setOnlyAway(v: Boolean) { _onlyAway.value = v; prefs.edit().putBoolean("onlyAway", v).apply() }
    fun setQuiet(v: Quiet) {
        _quiet.value = v
        prefs.edit().putBoolean("quiet", v.on).putInt("quietFrom", v.from).putInt("quietTo", v.to).apply()
    }
    fun setMuted(project: String, on: Boolean) {
        _muted.value = if (on) _muted.value + project else _muted.value - project
        prefs.edit().putStringSet("muted", _muted.value).apply()
    }
    fun setReplies(v: List<String>) { _replies.value = v; prefs.edit().putString("replies", v.joinToString("\n") { it.replace("\n", " ") }).apply() }
    fun setLive(v: Boolean) { _live.value = v; prefs.edit().putBoolean("live", v).apply() }

    /** Right now, by the phone's clock. */
    fun isQuiet(): Boolean {
        val now = java.util.Calendar.getInstance()
        return _quiet.value.covers(now.get(java.util.Calendar.HOUR_OF_DAY) * 60 + now.get(java.util.Calendar.MINUTE))
    }

    /** Does allowing this request need your fingerprint first? */
    fun needsBiometric(r: Request): Boolean = when (_biometric.value) {
        Biometric.Off -> false
        Biometric.Always -> r.kind == "permission" || r.kind == "plan"
        Biometric.Risky -> r.kind == "permission" && Risk.isRisky(r)
    }
}

/** Commands worth a second look. The computer uses the same patterns (src/Risk.h): keep the two in step. */
object Risk {
    private val any = setOf(RegexOption.IGNORE_CASE)
    private val patterns = listOf(
        Regex("""\brm\s+(-\w*[rf]\w*\s+)+"""), Regex("""\bRemove-Item\b.*-Recurse""", any),
        Regex("""\b(rmdir|rd|del)\s+/s\b""", any), Regex("""\bsudo\b"""),
        Regex("""\bgit\s+push\b"""), Regex("""\b(npm|pnpm|yarn|cargo|twine|gh)\s+(publish|release)\b"""),
        Regex("""\bgit\s+reset\s+--hard\b"""), Regex("""\bgit\s+clean\b"""),
        Regex("""\b(curl|wget|irm|iwr)\b[^|]*\|\s*(sh|bash|zsh|pwsh|iex)\b"""),
        Regex("""\bchmod\s+(-R\s+)?777\b"""),
        Regex("""\b(dd\s+\w+=|mkfs\w*|diskpart)|\bformat\s+[a-z]:|>\s*/dev/sd""", any),
        Regex("""\bdrop\s+(table|database)\b""", any), Regex("""\b(shutdown|reboot)\b"""),
        Regex("""--force\b|\s-f\s"""),
    )
    private val acts = Regex("delete|remove|send|publish|merge", RegexOption.IGNORE_CASE)

    fun isRisky(r: Request): Boolean = !r.risk.isNullOrEmpty() || when {
        r.tool == "Bash" || r.tool == "PowerShell" -> patterns.any { it.containsMatchIn(r.detail) }
        r.tool.startsWith("mcp__") -> acts.containsMatchIn(r.tool.substringAfter("mcp__").substringAfter("__", ""))
        else -> false
    }
}

/** Hours when notifications arrive without a sound, in minutes since midnight. */
data class Quiet(val on: Boolean, val from: Int, val to: Int) {
    /** "22:00 to 7:00" goes past midnight; the same time twice means the whole day. */
    fun covers(minute: Int): Boolean = on && when {
        from == to -> true
        from < to -> minute in from until to
        else -> minute >= from || minute < to
    }
}
