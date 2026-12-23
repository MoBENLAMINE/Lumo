package io.github.mobenlamine.lumo.companion

import org.json.JSONObject

// What the computer's PhoneDesk answers (src/PhoneDesk.cpp).

/** The wardrobe as it stands: the choices, what is really on the head ("auto" is headphones with music), and the sessions finished so far. */
data class Worn(val head: String, val worn: String, val outfit: String, val finished: Int) {
    companion object {
        fun parse(o: JSONObject) = Worn(o.optString("head"), o.optString("worn"), o.optString("outfit"), o.optInt("finished"))
    }
}

/** The island's timers. Ends are on the computer's clock, in ms; 0 while paused, when what is left (seconds) counts. */
data class Timers(
    val timerEnd: Long = 0, val timerLeft: Int = 0, val timerSet: Int = 0,
    val focusEnd: Long = 0, val focusLeft: Int = 0, val round: Int = 0, val rounds: Int = 4, val onBreak: Boolean = false,
    val named: List<Named> = emptyList(),
) {
    data class Named(val id: String, val name: String, val end: Long)

    /** The countdown is under way, or paused in the middle. */
    val timerOn: Boolean get() = timerEnd > 0 || timerLeft in 1 until timerSet
    val focusOn: Boolean get() = round > 0
    val ticking: Boolean get() = timerEnd > 0 || focusEnd > 0 || named.isNotEmpty()

    companion object {
        fun parse(o: JSONObject) = Timers(
            o.optDouble("timerEnd", 0.0).toLong(), o.optInt("timerLeft"), o.optInt("timerSet"),
            o.optDouble("focusEnd", 0.0).toLong(), o.optInt("focusLeft"), o.optInt("round"), o.optInt("rounds", 4), o.optBoolean("onBreak"),
            o.optJSONArray("named").objects().map { Named(it.optString("id"), it.optString("name"), it.optDouble("end", 0.0).toLong()) },
        )

        /** "4:05", "1:02:03". */
        fun clock(seconds: Long): String {
            val s = seconds.coerceAtLeast(0)
            val tail = (if (s >= 3600) "${s / 3600}:" + "${s / 60 % 60}".padStart(2, '0') else "${s / 60}") + ":" + "${s % 60}".padStart(2, '0')
            return tail
        }

        /** What is left of a countdown that ends at [end], rounded up like the island does. */
        fun left(end: Long, now: Long): Long = ((end - now).coerceAtLeast(0) + 999) / 1000
    }
}

data class PullRequest(
    val number: Int, val title: String, val url: String, val state: String, val draft: Boolean, val review: String,
    val checks: String, val passed: Int, val total: Int,
) {
    companion object {
        fun parse(o: JSONObject) = PullRequest(
            o.optInt("number"), o.optString("title"), o.optString("url"), o.optString("state"), o.optBoolean("draft"),
            o.optString("review"), o.optString("checks"), o.optInt("passed"), o.optInt("total"),
        )
    }
}

data class NowPlaying(
    val available: Boolean, val playing: Boolean, val title: String, val artist: String, val player: String,
    val length: Long, val position: Long, val canSeek: Boolean, val cover: String,
)

data class Note(val text: String, val at: Long)

data class ShelfItem(val id: String, val name: String, val isText: Boolean, val value: String)

/** The remote: what plays, the sound, the screen, the battery, how busy it is; and what you left there. */
data class Desk(
    val music: NowPlaying,
    val hasSound: Boolean, val volume: Int, val muted: Boolean, val micMuted: Boolean,
    val hasBrightness: Boolean, val brightness: Int,
    val hasBattery: Boolean, val battery: Int, val charging: Boolean, val minutesLeft: Int, val keepAwake: Boolean,
    val cpu: Int, val memory: Int, val gpu: Int, val uptime: String,
    val notes: List<Note>, val shelf: List<ShelfItem>,
) {
    companion object {
        fun parse(o: JSONObject): Desk {
            fun part(name: String) = o.optJSONObject(name) ?: JSONObject()
            val m = part("music")
            val sound = part("sound")
            val screen = part("screen")
            val power = part("power")
            val system = part("system")
            return Desk(
                NowPlaying(
                    m.optBoolean("available"), m.optBoolean("playing"), m.optString("title"), m.optString("artist"), m.optString("player"),
                    m.optLong("length"), m.optLong("position"), m.optBoolean("canSeek"), m.optString("cover"),
                ),
                sound.optBoolean("has"), sound.optInt("volume"), sound.optBoolean("muted"), sound.optBoolean("micMuted"),
                screen.optBoolean("has"), screen.optInt("brightness"),
                power.optBoolean("has"), power.optInt("percent"), power.optBoolean("charging"), power.optInt("minutesLeft"), power.optBoolean("keepAwake"),
                system.optDouble("cpu", 0.0).toInt(), system.optDouble("memory", 0.0).toInt(), system.optDouble("gpu", -1.0).toInt(), system.optString("uptime"),
                o.optJSONArray("notes").objects().map { Note(it.optString("text"), it.optLong("at")) },
                o.optJSONArray("shelf").objects().map { ShelfItem(it.optString("id"), it.optString("name"), it.optBoolean("text"), it.optString("value")) },
            )
        }
    }
}

/** What you and Claude did in the last days. */
data class Recap(
    val prompts: Int, val done: Int, val minutes: Int, val edits: Int, val added: Int, val removed: Int,
    val projects: List<Pair<String, Int>>, val days: List<Pair<String, Int>>,
) {
    companion object {
        fun parse(o: JSONObject) = Recap(
            o.optInt("prompts"), o.optInt("done"), o.optInt("minutes"), o.optInt("edits"), o.optInt("added"), o.optInt("removed"),
            o.optJSONArray("projects").objects().map { it.optString("name") to it.optInt("minutes") },
            o.optJSONArray("days").objects().map { it.optString("day") to it.optInt("minutes") },
        )
    }
}

/** A session of the past, found on the computer. */
data class PastSession(val id: String, val project: String, val cwd: String, val title: String, val at: Long) {
    companion object {
        fun parse(o: JSONObject) = PastSession(o.optString("id"), o.optString("project"), o.optString("cwd"), o.optString("title"), o.optLong("at"))
    }
}

data class ChatMessage(val mine: Boolean, val text: String)

data class Chat(val messages: List<ChatMessage>, val busy: Boolean) {
    companion object {
        fun parse(o: JSONObject) = Chat(
            // What Claude does between two messages ("tool") stays on the computer.
            o.optJSONArray("messages").objects().filter { it.optString("role") != "tool" }
                .map { ChatMessage(it.optString("role") == "user", it.optString("text")) }.filter { it.text.isNotBlank() },
            o.optBoolean("busy"),
        )
    }
}
