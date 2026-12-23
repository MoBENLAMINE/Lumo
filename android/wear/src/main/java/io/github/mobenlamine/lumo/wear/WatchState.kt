package io.github.mobenlamine.lumo.wear

import android.content.Context
import com.google.android.gms.wearable.DataMapItem
import com.google.android.gms.wearable.Wearable
import io.github.mobenlamine.lumo.companion.Look
import io.github.mobenlamine.lumo.companion.LookSide
import io.github.mobenlamine.lumo.companion.Looks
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
) {
    companion object {
        const val STATE_PATH = "/lumo/state"
        const val ACT_PATH = "/lumo/act"
        private const val PREFS = "state"

        fun parse(json: String): WatchState? = runCatching {
            val o = JSONObject(json)
            val a = o.optJSONArray("requests") ?: JSONArray()
            WatchState(
                o.optBoolean("paired"), o.optBoolean("online"), o.optString("mood", "idle"), o.optString("headline"),
                o.optInt("working"), o.optDouble("fiveHour", -1.0),
                (0 until a.length()).map { WatchRequest.parse(a.getJSONObject(it)) },
                (o.optJSONArray("sessions") ?: JSONArray()).let { s -> (0 until s.length()).map { WatchSession.parse(s.getJSONObject(it)) } },
                Look.parse(o.optJSONObject("look")).dark.onScreen(),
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

/** A session that finished: say what comes next. */
data class WatchSession(val computer: String, val id: String, val project: String, val text: String, val failed: Boolean) {
    companion object {
        fun parse(o: JSONObject) =
            WatchSession(o.optString("computer"), o.optString("id"), o.optString("project"), o.optString("text"), o.optBoolean("failed"))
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
