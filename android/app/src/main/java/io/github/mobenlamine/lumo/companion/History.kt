package io.github.mobenlamine.lumo.companion

import android.content.Context
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import org.json.JSONArray
import org.json.JSONObject
import java.io.File

/** What happened, kept on the phone: the answers you gave from it, and the sessions that finished. */
object History {
    data class Entry(
        val kind: String,      // "answer" or "session"
        val at: Long,
        val computer: String,
        val project: String,
        val title: String,     // the request's title, or the prompt
        val detail: String,    // what you answered, or the session's last message
        val outcome: String,   // allow / deny / … , or done / error
        val added: Int = 0,
        val removed: Int = 0,
    )

    private const val MAX = 300
    private lateinit var file: File
    private val _entries = MutableStateFlow<List<Entry>>(emptyList())
    val entries: StateFlow<List<Entry>> = _entries.asStateFlow()

    fun init(context: Context) {
        file = File(context.filesDir, "history.json")
        _entries.value = runCatching {
            val a = JSONArray(file.readText())
            (0 until a.length()).map { i ->
                val o = a.getJSONObject(i)
                Entry(
                    o.optString("kind"), o.optLong("at"), o.optString("computer"), o.optString("project"),
                    o.optString("title"), o.optString("detail"), o.optString("outcome"), o.optInt("added"), o.optInt("removed"),
                )
            }
        }.getOrDefault(emptyList())
    }

    @Synchronized
    fun add(e: Entry) {
        _entries.value = (listOf(e) + _entries.value).take(MAX)
        save()
    }

    @Synchronized
    fun clear() {
        _entries.value = emptyList()
        save()
    }

    private fun save() {
        val a = JSONArray()
        for (e in _entries.value) a.put(
            JSONObject().put("kind", e.kind).put("at", e.at).put("computer", e.computer).put("project", e.project)
                .put("title", e.title).put("detail", e.detail).put("outcome", e.outcome).put("added", e.added).put("removed", e.removed)
        )
        runCatching { file.writeText(a.toString()) }
    }
}
