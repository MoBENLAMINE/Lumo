package io.github.mobenlamine.lumo.wear

import android.content.Context
import com.google.android.gms.wearable.DataMapItem
import com.google.android.gms.wearable.Wearable
import io.github.mobenlamine.lumo.companion.Look
import io.github.mobenlamine.lumo.companion.LookSide
import io.github.mobenlamine.lumo.companion.Looks
import io.github.mobenlamine.lumo.companion.ui.Wear
import kotlinx.coroutines.tasks.await
import org.json.JSONArray
import org.json.JSONObject

/** What the phone shares with the watch (see WearBridge in the phone app). */
data class WatchState(
    val paired: Boolean,
    val online: Boolean,
    val mood: String,
    val headline: String,
    val working: Int,
    val fiveHour: Double,
    val requests: List<WatchRequest>,
    val sessions: List<WatchSession> = emptyList(),
    /** The phone's theme, its dark version, ready to draw. */
    val look: LookSide = Looks.classic.dark.onScreen(),
    /** The computer the watch dresses and drives. */
    val computer: String = "",
    val computerName: String = "",
    /** What Lumo wears; null from a computer that can't be driven from here. */
    val worn: WatchWear? = null,
    val timers: WatchTimers = WatchTimers(),
    val replies: List<String> = emptyList(),
    val sevenDay: Double = -1.0,
    /** When the five hours start again, in seconds since the epoch. */
    val fiveHourReset: Long = 0,
) {
    val wear: Wear get() = worn?.let { Wear(it.worn, it.outfit) } ?: Wear()

    companion object {
        const val STATE_PATH = "/lumo/state"
        const val ACT_PATH = "/lumo/act"
        const val ASK_PATH = "/lumo/ask"
        const val ANSWER_PATH = "/lumo/answer"
        private const val PREFS = "state"

        fun parse(json: String): WatchState? = runCatching {
            val o = JSONObject(json)
            val a = o.optJSONArray("requests") ?: JSONArray()
            WatchState(
                o.optBoolean("paired"), o.optBoolean("online"), o.optString("mood", "idle"), o.optString("headline"),
                o.optInt("working"), o.optDouble("fiveHour", -1.0),
                (0 until a.length()).map { WatchRequest.parse(a.getJSONObject(it)) },
                o.optJSONArray("sessions").objects().map(WatchSession::parse),
                Look.parse(o.optJSONObject("look")).dark.onScreen(),
                o.optString("computer"), o.optString("computerName"),
                o.optJSONObject("wear")?.let { WatchWear(it.optString("head"), it.optString("worn"), it.optString("outfit"), it.optInt("finished")) },
                WatchTimers.parse(o.optJSONObject("timers") ?: JSONObject()),
                (o.optJSONArray("replies") ?: JSONArray()).let { r -> (0 until r.length()).map { r.getString(it) } },
                o.optDouble("sevenDay", -1.0), o.optLong("fiveHourReset"),
            )
        }.getOrNull()

        /** The last state seen, kept so the complication and a cold start have something to show. */
        fun cached(context: Context): WatchState? =
            context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).getString("json", null)?.let(::parse)

        fun cache(context: Context, json: String) =
            context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit().putString("json", json).apply()

        /** Asks the Data Layer for the phone's latest state. */
        suspend fun fetch(context: Context): String? = runCatching {
            val items = Wearable.getDataClient(context).dataItems.await()
            try {
                items.firstOrNull { it.uri.path == STATE_PATH }?.let { DataMapItem.fromDataItem(it).dataMap.getString("json") }
            } finally {
                items.release()
            }
        }.getOrNull()
    }
}

internal fun JSONArray?.objects(): List<JSONObject> = if (this == null) emptyList() else (0 until length()).mapNotNull { optJSONObject(it) }

data class WatchWear(val head: String, val worn: String, val outfit: String, val finished: Int)

/** The computer's timers, on this watch's clock; an end of 0 is a pause, when what is left (seconds) counts. */
data class WatchTimers(
    val timerEnd: Long = 0, val timerLeft: Int = 0, val timerSet: Int = 0,
    val focusEnd: Long = 0, val focusLeft: Int = 0, val round: Int = 0, val rounds: Int = 4, val onBreak: Boolean = false,
    val named: List<Named> = emptyList(),
) {
    data class Named(val id: String, val name: String, val end: Long)

    val timerOn: Boolean get() = timerEnd > 0 || timerLeft in 1 until timerSet

    /** The seconds left of the countdown that ends first, or null when none runs. */
    fun next(now: Long): Long? = (listOf(timerEnd, focusEnd) + named.map { it.end }).filter { it > now }.minOrNull()?.let { left(it, now) }

    companion object {
        fun parse(o: JSONObject) = WatchTimers(
            o.optLong("timerEnd"), o.optInt("timerLeft"), o.optInt("timerSet"),
            o.optLong("focusEnd"), o.optInt("focusLeft"), o.optInt("round"), o.optInt("rounds", 4), o.optBoolean("onBreak"),
            o.optJSONArray("named").objects().map { Named(it.optString("id"), it.optString("name"), it.optLong("end")) },
        )

        fun left(end: Long, now: Long): Long = ((end - now).coerceAtLeast(0) + 999) / 1000

        /** "4:05", "1:02:03". */
        fun clock(seconds: Long): String {
            val s = seconds.coerceAtLeast(0)
            return (if (s >= 3600) "${s / 3600}:" + "${s / 60 % 60}".padStart(2, '0') else "${s / 60}") + ":" + "${s % 60}".padStart(2, '0')
        }
    }
}

data class WatchTask(val text: String, val status: String)

data class WatchSession(
    val computer: String, val id: String, val project: String, val text: String, val failed: Boolean,
    val name: String = "", val status: String = "done", val activity: String = "", val canTell: Boolean = true,
    val added: Int = 0, val removed: Int = 0, val context: Int = -1, val tasks: List<WatchTask> = emptyList(),
    val pr: String = "", val checks: String = "",
) {
    val done: Int get() = tasks.count { it.status == "completed" }

    companion object {
        fun parse(o: JSONObject) = WatchSession(
            o.optString("computer"), o.optString("id"), o.optString("project"), o.optString("text"), o.optBoolean("failed"),
            o.optString("name"), o.optString("status", "done"), o.optString("activity"), o.optBoolean("canTell", true),
            o.optInt("added"), o.optInt("removed"), o.optInt("context", -1),
            o.optJSONArray("tasks").objects().map { WatchTask(it.optString("text"), it.optString("status")) },
            o.optString("pr"), o.optString("checks"),
        )
    }
}

data class WatchQuestion(val text: String, val options: List<String>)

data class WatchRequest(
    val computer: String,
    val computerName: String,
    val id: String,
    val kind: String,
    val title: String,
    val project: String,
    val detail: String,
    val question: WatchQuestion?,
    val canAlways: Boolean,
    val guarded: Boolean,
    val risky: Boolean,
) {
    companion object {
        fun parse(o: JSONObject) = WatchRequest(
            o.optString("computer"), o.optString("computerName"), o.optString("id"), o.optString("kind"), o.optString("title"),
            o.optString("project"), o.optString("detail"),
            o.optJSONObject("question")?.let { q ->
                val opts = q.optJSONArray("options") ?: JSONArray()
                WatchQuestion(q.optString("text"), (0 until opts.length()).map { opts.getString(it) })
            },
            o.optBoolean("canAlways"), o.optBoolean("guarded"), o.optBoolean("risky"),
        )
    }
}
