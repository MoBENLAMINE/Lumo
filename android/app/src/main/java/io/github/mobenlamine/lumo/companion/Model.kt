package io.github.mobenlamine.lumo.companion

import org.json.JSONArray
import org.json.JSONObject

/** What the island shows, as /v1/state sends it. */
data class LumoState(
    val version: Int,
    val now: Long,
    val name: String,
    val mood: String,
    val headline: String,
    val headlineProject: String,
    val headlineColor: String,
    val usage: Usage,
    val sessions: List<Session>,
    val requests: List<Request>,
    /** Nobody is at the computer: its screen is locked, or untouched for a while. */
    val away: Boolean = false,
    /** The theme it wears; Classic from a Lumo that doesn't say. */
    val look: Look = Looks.classic,
) {
    companion object {
        fun parse(o: JSONObject) = LumoState(
            version = o.optInt("v"),
            now = o.optLong("now"),
            name = o.optString("name"),
            mood = o.optString("mood", "idle"),
            headline = o.optString("headline"),
            headlineProject = o.optString("headlineProject"),
            headlineColor = o.optString("headlineColor", "#D97757"),
            usage = Usage.parse(o.optJSONObject("usage") ?: JSONObject()),
            sessions = o.optJSONArray("sessions").objects().map(Session::parse),
            requests = o.optJSONArray("requests").objects().map(Request::parse),
            away = o.optBoolean("away"),
            look = Look.parse(o.optJSONObject("look")),
        )
    }
}

/** Plan usage, in percent; resets in seconds since the epoch. */
data class Usage(val has: Boolean, val fiveHour: Double, val sevenDay: Double, val fiveHourReset: Long, val sevenDayReset: Long) {
    companion object {
        fun parse(o: JSONObject) = Usage(
            o.optBoolean("has"), o.optDouble("fiveHour", 0.0), o.optDouble("sevenDay", 0.0),
            o.optLong("fiveHourReset"), o.optLong("sevenDayReset"),
        )
    }
}

data class Step(val icon: String, val text: String, val kind: String, val at: Long)

data class DiffLine(val type: String, val text: String)

data class FileDiff(val file: String, val path: String, val added: Int, val removed: Int, val lines: List<DiffLine>, val cut: Int, val at: Long)

data class Session(
    val id: String,
    val agent: String,
    val agentName: String,
    val agentColor: String,
    val project: String,
    val cwd: String,
    val status: String,
    val activity: String,
    val prompt: String,
    val lastMessage: String,
    val added: Int,
    val removed: Int,
    val tools: Int,
    val model: String,
    val startedAt: Long,
    val updatedAt: Long,
    val url: String,
    val steps: List<Step>,
    val diffs: List<FileDiff>,
    /** Messages Claude reads when it finishes what it is doing. */
    val queued: List<String> = emptyList(),
) {
    /** A session in the cloud has its own page to write in. */
    val canTell: Boolean get() = !id.startsWith("cloud:")

    companion object {
        fun parse(o: JSONObject) = Session(
            id = o.optString("sessionId"),
            agent = o.optString("agent"),
            agentName = o.optString("agentName", "Claude Code"),
            agentColor = o.optString("agentColor", "#D97757"),
            project = o.optString("project"),
            cwd = o.optString("cwd"),
            status = o.optString("status", "idle"),
            activity = o.optString("activity"),
            prompt = o.optString("prompt"),
            lastMessage = o.optString("lastMessage"),
            added = o.optInt("added"),
            removed = o.optInt("removed"),
            tools = o.optInt("tools"),
            model = o.optString("model"),
            startedAt = o.optLong("startedAt"),
            updatedAt = o.optLong("updatedAt"),
            url = o.optString("url"),
            steps = o.optJSONArray("steps").objects().map {
                Step(it.optString("icon"), it.optString("text"), it.optString("kind"), it.optLong("at"))
            },
            diffs = o.optJSONArray("diffs").objects().map { d ->
                FileDiff(
                    d.optString("file"), d.optString("path"), d.optInt("added"), d.optInt("removed"),
                    d.optJSONArray("lines").objects().map { DiffLine(it.optString("t"), it.optString("s")) },
                    d.optInt("cut"), d.optLong("at"),
                )
            },
            queued = o.optJSONArray("queued").let { a -> if (a == null) emptyList() else (0 until a.length()).map { a.optString(it) } },
        )
    }
}

data class Option(val label: String, val description: String)

data class Question(val question: String, val header: String, val multiSelect: Boolean, val options: List<Option>)

/** Something an agent waits on: a permission, a plan, questions, or a notice. */
data class Request(
    val id: String,
    val sessionId: String,
    val agent: String,
    val agentColor: String,
    val project: String,
    val kind: String,
    val tool: String,
    val title: String,
    val detail: String,
    val questions: List<Question>,
    val canAlways: Boolean,
    val createdAt: Long,
    /** What it could do ("delete", "publish"…), "" when nothing special, null from a Lumo that doesn't say. */
    val risk: String? = null,
) {
    companion object {
        fun parse(o: JSONObject) = Request(
            id = o.optString("requestId"),
            sessionId = o.optString("sessionId"),
            agent = o.optString("agent"),
            agentColor = o.optString("agentColor", "#D97757"),
            project = o.optString("project"),
            kind = o.optString("kind", "permission"),
            tool = o.optString("tool"),
            title = o.optString("title"),
            detail = o.optString("detail"),
            questions = o.optJSONArray("questions").objects().map { q ->
                Question(
                    q.optString("question"), q.optString("header"), q.optBoolean("multiSelect"),
                    q.optJSONArray("options").objects().map { Option(it.optString("label"), it.optString("description")) },
                )
            },
            canAlways = o.optBoolean("canAlways"),
            createdAt = o.optLong("createdAt"),
            risk = if (o.has("risk")) o.optString("risk") else null,
        )
    }
}

internal fun JSONArray?.objects(): List<JSONObject> =
    if (this == null) emptyList() else (0 until length()).mapNotNull { optJSONObject(it) }
