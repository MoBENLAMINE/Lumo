package io.github.mobenlamine.lumo.companion

import android.content.Context
import android.widget.Toast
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
    const val ASK_PATH = "/lumo/ask"
    const val ANSWER_PATH = "/lumo/answer"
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
        // The sessions, the busiest first: how far along they are, their last words, and what comes next from the wrist.
        val sessions = JSONArray()
        val order = listOf("waiting", "working", "error", "done")
        states.flatMap { (c, s) -> s.sessions.map { Triple(c, s, it) } }
            .sortedWith(compareBy<Triple<Computer, LumoState, Session>> { order.indexOf(it.third.status).let { i -> if (i < 0) 9 else i } }.thenByDescending { it.third.updatedAt })
            .take(8)
            .forEach { (c, state, s) ->
                val pr = state.pullRequests[s.cwd]
                sessions.put(
                    JSONObject().put("computer", c.id).put("id", s.id).put("project", s.project.ifEmpty { s.agentName })
                        .put("name", s.name).put("status", s.status).put("activity", s.activity.take(120))
                        .put("failed", s.status == "error").put("text", Markdown.plain(s.lastMessage.ifEmpty { s.activity }).take(1200))
                        .put("canTell", s.canTell).put("added", s.added).put("removed", s.removed).put("context", s.context)
                        .put("tasks", JSONArray(s.tasks.take(12).map { JSONObject().put("text", it.text.take(80)).put("status", it.status) }))
                        .put("pr", pr?.let { "#${it.number} ${it.title}".take(90) }.orEmpty()).put("checks", pr?.checks.orEmpty())
                )
            }
        val waiting = requests.length()
        val working = states.sumOf { (_, s) -> s.sessions.count { it.status == "working" } }
        val first = states.firstOrNull()?.second
        // The one on the phone's screen, unless it is off.
        val main = states.firstOrNull { (c, _) -> c.id == Lumo.selected.value && c.link.value == Link.Online }
            ?: states.firstOrNull { (c, _) -> c.link.value == Link.Online } ?: states.firstOrNull()
        val json = JSONObject()
            .put("paired", all.isNotEmpty())
            .put("online", all.any { it.link.value == Link.Online })
            .put("mood", if (waiting > 0) "alert" else first?.mood ?: "idle")
            .put("headline", first?.headline.orEmpty())
            .put("working", working)
            .put("requests", requests)
            .put("sessions", sessions)
            // The computer the watch dresses and drives.
            .put("computer", main?.first?.id.orEmpty()).put("computerName", main?.first?.name.orEmpty())
            .put("wear", main?.second?.wear?.let {
                JSONObject().put("head", it.head).put("worn", it.worn).put("outfit", it.outfit).put("finished", it.finished)
            })
            .put("timers", main?.second?.let { timers(it) })
            .put("replies", JSONArray(replies(context)))
            .put("sevenDay", first?.usage?.takeIf { it.has }?.sevenDay ?: -1.0)
            .put("fiveHourReset", first?.usage?.fiveHourReset ?: 0)
            .put("fiveHour", first?.usage?.takeIf { it.has }?.fiveHour ?: -1.0)
            // The watch is always dark.
            .put("look", Prefs.wornLook().let { JSONObject().put("id", it.id).put("dark", it.dark.toJson()) })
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

/** The timers, on the phone's clock, which the watch keeps too. To the second: the two clocks never agree to the millisecond. */
private fun timers(s: LumoState): JSONObject {
    fun here(end: Long) = if (end <= 0) 0 else (end - s.skew + 500) / 1000 * 1000
    val t = s.timers
    return JSONObject()
        .put("timerEnd", here(t.timerEnd)).put("timerLeft", t.timerLeft).put("timerSet", t.timerSet)
        .put("focusEnd", here(t.focusEnd)).put("focusLeft", t.focusLeft).put("round", t.round).put("rounds", t.rounds).put("onBreak", t.onBreak)
        .put("named", JSONArray(t.named.map { JSONObject().put("id", it.id).put("name", it.name).put("end", here(it.end)) }))
}

/** The quick replies: yours, then the app's. */
private fun replies(context: Context): List<String> = Prefs.replies.value.take(6) +
    listOf(R.string.reply_continue, R.string.reply_tests, R.string.reply_commit, R.string.reply_explain).map(context::getString)

/** What the watch may ask of the computer, and what it gets back: only what fits its screen. */
private suspend fun askFor(o: JSONObject): JSONObject? {
    val computer = o.optString("computer")
    val body = o.optJSONObject("body") ?: JSONObject()
    return when (val what = o.optString("what")) {
        "wear" -> JSONObject().takeIf {
            Lumo.dress(computer, body.optString("head").takeIf { body.has("head") }, body.optString("outfit").takeIf { body.has("outfit") })
        }
        "desk" -> Lumo.ask(computer, what)?.apply {
            remove("shelf")
            optJSONObject("music")?.remove("cover")
            optJSONArray("notes")?.let { a -> put("notes", JSONArray((0 until minOf(a.length(), 6)).map { a.get(it) })) }
        }
        "chat" -> Lumo.ask(computer, what, body)?.let(Chat::parse)?.let { chat ->
            JSONObject().put("busy", chat.busy).put("messages", JSONArray(chat.messages.takeLast(6).map {
                JSONObject().put("mine", it.mine).put("text", Markdown.plain(it.text).take(1500))
            }))
        }
        "music", "sound", "screen", "timer", "note", "folders", "launch" -> Lumo.ask(computer, what, body)
        // The watch locks the computer; to put it to sleep, the phone asks you first.
        "power" -> if (body.optString("action") in setOf("lock", "keepAwake")) Lumo.ask(computer, what, body) else null
        else -> null
    }
}

/** An answer from the watch: {"computer", "request", "action", "label"?, "question"?, "text"?}. */
class WearActions : WearableListenerService() {
    override fun onMessageReceived(event: MessageEvent) {
        if (event.path == WearBridge.ASK_PATH) {
            val o = runCatching { JSONObject(String(event.data, Charsets.UTF_8)) }.getOrNull() ?: return
            Lumo.launch {
                val answer = JSONObject().put("n", o.optLong("n")).put("answer", askFor(o))
                runCatching {
                    Wearable.getMessageClient(applicationContext).sendMessage(event.sourceNodeId, WearBridge.ANSWER_PATH, answer.toString().toByteArray())
                }
            }
            return
        }
        if (event.path != WearBridge.ACT_PATH) return
        val o = runCatching { JSONObject(String(event.data, Charsets.UTF_8)) }.getOrNull() ?: return
        val computer = o.optString("computer")
        val requestId = o.optString("request")
        val action = o.optString("action")
        val text = o.optString("text").trim()
        if (action == "prompt") {
            if (text.isNotEmpty()) Lumo.launch {
                if (Lumo.tell(computer, requestId, text) == null)
                    Toast.makeText(this@WearActions, R.string.tell_failed, Toast.LENGTH_LONG).show()
            }
            return
        }
        if (action !in setOf("allow", "always", "deny", "keepPlanning", "answer")) return
        val request = Lumo.computer(computer)?.state?.value?.requests?.firstOrNull { it.id == requestId } ?: return
        if ((action == "allow" || action == "always") && Prefs.needsBiometric(request)) return
        Lumo.launch {
            Lumo.act(computer, requestId, action) {
                if (action == "answer") put("answers", JSONObject().put(o.optString("question"), o.optString("label")))
                if (action == "deny") put("reason", text.ifEmpty { "Denied from the watch" })
                if (action == "keepPlanning") put("feedback", text)
            }
        }
    }
}
