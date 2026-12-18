package io.github.mobenlamine.lumo.companion

import android.content.Context
import com.google.android.gms.wearable.MessageEvent
import com.google.android.gms.wearable.PutDataMapRequest
import com.google.android.gms.wearable.Wearable
import com.google.android.gms.wearable.WearableListenerService
import org.json.JSONArray
import org.json.JSONObject

/**
 * The watch's window on Lumo. The phone keeps the connections to the computers;
 * the watch gets a small summary through the Wear OS Data Layer and sends its
 * answers back as messages. No pairing or setup on the watch: same app, same key.
 */
object WearBridge {
    const val STATE_PATH = "/lumo/state"
    const val ACT_PATH = "/lumo/act"
    private var last = ""

    /** What the watch shows: Lumo's mood, a headline and the waiting requests. */
    fun publish(context: Context) {
        val all = Lumo.computers.value
        val states = all.mapNotNull { c -> c.state.value?.let { c to it } }
        val requests = JSONArray()
        for ((c, s) in states) for (r in s.requests.take(10)) requests.put(
            JSONObject()
                .put("computer", c.id).put("computerName", c.name).put("id", r.id).put("kind", r.kind)
                .put("title", r.title).put("project", r.project)
                .put("detail", Markdown.plain(r.detail).take(300))
                .put("question", r.questions.singleOrNull()?.takeIf { !it.multiSelect && it.options.size in 1..4 }?.let { q ->
                    JSONObject().put("text", q.question).put("options", JSONArray(q.options.map { it.label }))
                })
                .put("canAlways", r.canAlways)
                // A guarded Allow needs your fingerprint on the phone: the watch can only deny it.
                .put("guarded", Prefs.needsBiometric(r))
                .put("risky", r.kind == "permission" && Risk.isRisky(r))
        )
        val waiting = requests.length()
        val working = states.sumOf { (_, s) -> s.sessions.count { it.status == "working" } }
        val first = states.firstOrNull()?.second
        val json = JSONObject()
            .put("paired", all.isNotEmpty())
            .put("online", all.any { it.link.value == Link.Online })
            .put("mood", if (waiting > 0) "alert" else first?.mood ?: "idle")
            .put("headline", first?.headline.orEmpty())
            .put("working", working)
            .put("requests", requests)
            .put("fiveHour", first?.usage?.takeIf { it.has }?.fiveHour ?: -1.0)
            .toString()
        synchronized(this) {
            if (json == last) return
            last = json
        }
        runCatching {
            val put = PutDataMapRequest.create(STATE_PATH).apply {
                dataMap.putString("json", json)
                dataMap.putLong("at", System.currentTimeMillis())
            }.asPutDataRequest().setUrgent()
            Wearable.getDataClient(context).putDataItem(put)
        }
    }
}

/** An answer from the watch: {"computer", "request", "action", "label"?, "question"?}. */
class WearActions : WearableListenerService() {
    override fun onMessageReceived(event: MessageEvent) {
        if (event.path != WearBridge.ACT_PATH) return
        val o = runCatching { JSONObject(String(event.data, Charsets.UTF_8)) }.getOrNull() ?: return
        val computer = o.optString("computer")
        val requestId = o.optString("request")
        val action = o.optString("action")
        if (action !in setOf("allow", "always", "deny", "keepPlanning", "answer")) return
        val request = Lumo.computer(computer)?.state?.value?.requests?.firstOrNull { it.id == requestId } ?: return
        if ((action == "allow" || action == "always") && Prefs.needsBiometric(request)) return
        Lumo.launch {
            Lumo.act(computer, requestId, action) {
                if (action == "answer") put("answers", JSONObject().put(o.optString("question"), o.optString("label")))
                if (action == "deny") put("reason", "Denied from the watch")
                if (action == "keepPlanning") put("feedback", "")
            }
        }
    }
}
