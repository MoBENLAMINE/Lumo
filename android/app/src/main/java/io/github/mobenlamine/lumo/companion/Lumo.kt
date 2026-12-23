package io.github.mobenlamine.lumo.companion

import android.content.Context
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import org.json.JSONObject

/** How the phone and a computer are getting on. */
enum class Link { Connecting, Online, Offline, Rejected, Outdated }

/** One paired computer: its pairing, what its Lumo shows, and how the link is. */
class Computer internal constructor(pairing: Pairing) {
    val id: String = pairing.id
    internal val _pairing = MutableStateFlow(pairing)
    val pairing: StateFlow<Pairing> = _pairing.asStateFlow()
    internal val _state = MutableStateFlow<LumoState?>(null)
    val state: StateFlow<LumoState?> = _state.asStateFlow()
    internal val _link = MutableStateFlow(Link.Connecting)
    val link: StateFlow<Link> = _link.asStateFlow()
    internal var job: Job? = null
    internal val client = LumoClient { moved -> Lumo.moved(id, moved) }

    /** The computer's own name once it said it, else the one in its code. */
    val name: String get() = _state.value?.name?.takeIf { it.isNotBlank() } ?: _pairing.value.name
}

/**
 * The connections to every paired Lumo, shared by the screen and the background
 * service: they run while either of them wants them, and keep the latest states.
 */
object Lumo {
    private lateinit var app: Context
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)

    private val _computers = MutableStateFlow<List<Computer>>(emptyList())
    val computers: StateFlow<List<Computer>> = _computers.asStateFlow()
    /** The computer the screen shows. */
    val selected = MutableStateFlow<String?>(null)

    /** The screen is in front: it shows requests itself, no need to notify. */
    @Volatile var inFront = false

    private var users = 0

    fun init(context: Context) {
        app = context.applicationContext
        _computers.value = Pairing.loadAll(app).map(::Computer)
        selected.value = _computers.value.firstOrNull()?.id
    }

    fun computer(id: String?): Computer? = _computers.value.firstOrNull { it.id == id }

    @Synchronized
    fun acquire() {
        users++
        for (c in _computers.value) start(c)
    }

    @Synchronized
    fun release() {
        users = (users - 1).coerceAtLeast(0)
        if (users == 0) for (c in _computers.value) {
            c.job?.cancel()
            c.job = null
        }
    }

    private fun start(c: Computer) {
        if (users > 0 && c.job?.isActive != true) c.job = scope.launch { loop(c) }
    }

    /** Adds a computer, or refreshes one already paired (same secret). */
    @Synchronized
    fun pair(pairing: Pairing) {
        val existing = computer(pairing.id)
        if (existing != null) {
            existing._pairing.value = pairing
            existing.job?.cancel()
            existing.job = null
            existing._link.value = Link.Connecting
            start(existing)
        } else {
            val c = Computer(pairing)
            _computers.value = _computers.value + c
            start(c)
        }
        selected.value = pairing.id
        save()
    }

    @Synchronized
    fun unpair(id: String) {
        val c = computer(id) ?: return
        c.job?.cancel()
        _computers.value = _computers.value - c
        if (selected.value == id) selected.value = _computers.value.firstOrNull()?.id
        Notifier.clearComputer(app, id)
        save()
        Surfaces.refresh(app)
    }

    internal fun moved(id: String, pairing: Pairing) {
        computer(id)?._pairing?.value = pairing
        save()
    }

    private fun save() = Pairing.saveAll(app, _computers.value.map { it.pairing.value })

    /** Try again now instead of waiting for the next attempt. */
    @Synchronized
    fun retry() {
        for (c in _computers.value) if (c.link.value != Link.Online) {
            c.job?.cancel()
            c.job = null
            c._link.value = Link.Connecting
            start(c)
        }
    }

    /** The phone moved to another network: what was open on the old one is dead. */
    @Synchronized
    fun reconnect() {
        for (c in _computers.value) {
            c.job?.cancel()
            c.job = null
            start(c)
        }
    }

    private suspend fun loop(c: Computer) {
        var since = -1
        var backoff = 1_000L
        while (true) {
            try {
                val target = if (since < 0) "/v1/state" else "/v1/state?since=$since"
                // Lumo holds the answer up to 25 s while nothing changes.
                val r = c.client.request(c.pairing.value, "GET", target, readTimeoutMs = 40_000)
                if (r.code == 200) {
                    val s = LumoState.parse(r.json)
                    val previous = c._state.value
                    since = s.version
                    c._state.value = s
                    if (c.id == selected.value) Prefs.setComputerLook(s.look)
                    c._link.value = Link.Online
                    backoff = 1_000L
                    Notifier.update(app, c, previous, s, inFront)
                    recordFinished(c, previous, s)
                    Surfaces.refresh(app)
                } else {
                    delay(backoff)
                }
            } catch (e: CancellationException) {
                throw e
            } catch (e: RejectedException) {
                c._link.value = Link.Rejected
                since = -1
                Surfaces.refresh(app)
                delay(15_000)
            } catch (e: OutdatedException) {
                c._link.value = Link.Outdated
                since = -1
                Surfaces.refresh(app)
                delay(60_000)
            } catch (e: Exception) {
                val before = c._link.value
                c._link.value = Link.Offline
                if (before != Link.Offline) Surfaces.refresh(app)
                since = -1
                delay(backoff)
                backoff = (backoff * 2).coerceAtMost(30_000L)
            }
        }
    }

    private fun recordFinished(c: Computer, previous: LumoState?, s: LumoState) {
        if (previous == null) return
        val before = previous.sessions.associateBy { it.id }
        for (x in s.sessions) {
            val was = before[x.id]?.status ?: continue
            if (was == x.status || (x.status != "done" && x.status != "error")) continue
            History.add(
                History.Entry(
                    "session", s.now.takeIf { it > 0 } ?: System.currentTimeMillis(), c.name, x.project.ifEmpty { x.agentName },
                    x.prompt, x.lastMessage, x.status, x.added, x.removed,
                )
            )
        }
    }

    /**
     * Answers a request: allow, always, deny, terminal, keepPlanning (with
     * feedback) or answer (with answers: question → label or labels).
     */
    suspend fun act(computerId: String, requestId: String, action: String, extra: JSONObject.() -> Unit = {}): Boolean {
        val c = computer(computerId) ?: return false
        val request = c.state.value?.requests?.firstOrNull { it.id == requestId }
        val body = JSONObject().apply { put("action", action); extra() }
        return try {
            val ok = c.client.request(c.pairing.value, "POST", "/v1/requests/$requestId", body.toString()).code == 200
            if (ok) {
                Notifier.cancelRequest(app, computerId, requestId)
                // Show it gone at once; the next state confirms.
                c._state.value = c._state.value?.let { s -> s.copy(requests = s.requests.filter { it.id != requestId }) }
                if (request != null) History.add(
                    History.Entry(
                        "answer", System.currentTimeMillis(), c.name, request.project, request.title,
                        body.optString("feedback").ifEmpty { body.optString("reason") }.ifEmpty { body.optString("command") }.ifEmpty { body.optJSONObject("answers")?.toString().orEmpty() }, action,
                    )
                )
                Surfaces.refresh(app)
            }
            ok
        } catch (e: CancellationException) {
            throw e
        } catch (e: Exception) {
            false
        }
    }

    suspend fun dismiss(computerId: String, sessionId: String): Boolean {
        val c = computer(computerId) ?: return false
        return runCatching {
            c.client.request(c.pairing.value, "POST", "/v1/sessions/${java.net.URLEncoder.encode(sessionId, "UTF-8")}/dismiss").code == 200
        }.getOrDefault(false)
    }

    /**
     * Writes to a session, like typing in its terminal. Returns how it went out:
     * "sent", "queued" (Claude reads it when it finishes) or "other" (Lumo
     * resumes the session with it on the computer); null when it didn't.
     */
    suspend fun tell(computerId: String, sessionId: String, text: String): String? {
        val c = computer(computerId) ?: return null
        val target = "/v1/sessions/${java.net.URLEncoder.encode(sessionId, "UTF-8")}/prompt"
        return try {
            c.client.request(c.pairing.value, "POST", target, JSONObject().put("text", text).toString())
                .takeIf { it.code == 200 }?.json?.optString("how")?.ifEmpty { null }
        } catch (e: CancellationException) {
            throw e
        } catch (e: Exception) {
            null
        }
    }

    /**
     * Anything else the computer can do for the phone (its PhoneDesk): wear, desk, music,
     * launch, find… Null when it didn't: too far, too old, or it said no.
     */
    suspend fun ask(computerId: String, what: String, body: JSONObject = JSONObject(), timeoutMs: Int = 10_000): JSONObject? {
        val c = computer(computerId) ?: return null
        return try {
            c.client.request(c.pairing.value, "POST", "/v1/do/$what", body.toString(), readTimeoutMs = timeoutMs)
                .takeIf { it.code == 200 }?.json
        } catch (e: CancellationException) {
            throw e
        } catch (e: Exception) {
            null
        }
    }

    /** Dresses the computer's Lumo, and so this one: shown at once, put back if the computer says no. */
    suspend fun dress(computerId: String, head: String? = null, outfit: String? = null): Boolean {
        val c = computer(computerId) ?: return false
        // Not known yet when the watch asks while the app sleeps: the computer still changes.
        val before = c.state.value?.wear
        if (before != null) c._state.value = c._state.value?.copy(wear = before.copy(
            head = head ?: before.head, outfit = outfit ?: before.outfit,
            worn = head?.let { if (it == "auto") "" else it } ?: before.worn,
        ))
        val answer = ask(computerId, "wear", JSONObject().apply {
            if (head != null) put("head", head)
            if (outfit != null) put("outfit", outfit)
        })
        c._state.value = c._state.value?.copy(wear = answer?.let(Worn::parse) ?: before)
        Surfaces.refresh(app)
        return answer != null
    }

    /** Puts a text or a file on the computer's shelf. */
    suspend fun share(computerId: String, what: JSONObject): Boolean {
        val c = computer(computerId) ?: return false
        return try {
            c.client.request(c.pairing.value, "POST", "/v1/shelf", what.toString(), readTimeoutMs = 30_000).code == 200
        } catch (e: CancellationException) {
            throw e
        } catch (e: Exception) {
            false
        }
    }

    /** Checks a freshly scanned pairing before keeping it. Returns the computer's name. */
    suspend fun hello(pairing: Pairing): Result<String> = runCatching {
        var current = pairing
        val probe = LumoClient { current = it }
        // The phone says its name, so the computer can list it. An older Lumo only knows the bare hello.
        val device = JSONObject().put("device", deviceName()).toString()
        val r = probe.request(pairing, "POST", "/v1/hello", device).takeIf { it.code == 200 }
            ?: probe.request(current, "GET", "/v1/hello")
        if (r.code != 200) throw IllegalStateException("HTTP ${r.code}")
        val name = r.json.optString("name").ifBlank { pairing.name }
        pair(current.copy(name = name))
        name
    }

    private fun deviceName(): String {
        val maker = android.os.Build.MANUFACTURER.orEmpty().replaceFirstChar { it.uppercase() }
        val model = android.os.Build.MODEL.orEmpty()
        return (if (model.startsWith(maker, ignoreCase = true)) model else "$maker $model").trim().ifEmpty { "Android" }
    }

    fun launch(block: suspend CoroutineScope.() -> Unit) = scope.launch(block = block)
}
