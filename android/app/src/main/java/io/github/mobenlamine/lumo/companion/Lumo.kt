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

/** How the phone and the computer are getting on. */
enum class Link { Unpaired, Connecting, Online, Offline, Rejected }

/**
 * The one connection to Lumo, shared by the screen and the background service:
 * it runs while either of them wants it, and keeps the latest state.
 */
object Lumo {
    private lateinit var app: Context
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private val client = LumoClient { moved -> setPairing(moved, restart = false) }

    private val _pairing = MutableStateFlow<Pairing?>(null)
    val pairing: StateFlow<Pairing?> = _pairing.asStateFlow()
    private val _state = MutableStateFlow<LumoState?>(null)
    val state: StateFlow<LumoState?> = _state.asStateFlow()
    private val _link = MutableStateFlow(Link.Unpaired)
    val link: StateFlow<Link> = _link.asStateFlow()

    /** The screen is in front: it shows requests itself, no need to notify. */
    @Volatile var inFront = false

    private var users = 0
    private var job: Job? = null

    fun init(context: Context) {
        app = context.applicationContext
        _pairing.value = Pairing.load(app)
        _link.value = if (_pairing.value == null) Link.Unpaired else Link.Connecting
    }

    @Synchronized
    fun acquire() {
        users++
        if (job?.isActive != true) job = scope.launch { loop() }
    }

    @Synchronized
    fun release() {
        users = (users - 1).coerceAtLeast(0)
        if (users == 0) {
            job?.cancel()
            job = null
        }
    }

    fun pair(pairing: Pairing) {
        _state.value = null
        Notifier.clearAll(app)
        setPairing(pairing, restart = true)
    }

    fun unpair() {
        setPairing(null, restart = true)
        _state.value = null
        Notifier.clearAll(app)
    }

    private fun setPairing(pairing: Pairing?, restart: Boolean) {
        Pairing.save(app, pairing)
        _pairing.value = pairing
        if (pairing == null) _link.value = Link.Unpaired
        if (restart) synchronized(this) {
            job?.cancel()
            job = if (users > 0 && pairing != null) scope.launch { loop() } else null
            if (pairing != null) _link.value = Link.Connecting
        }
    }

    /** Try again now instead of waiting for the next attempt. */
    fun retry() = setPairing(_pairing.value, restart = true)

    private suspend fun loop() {
        var since = -1
        var backoff = 1_000L
        while (true) {
            val pairing = _pairing.value ?: return
            try {
                val target = if (since < 0) "/v1/state" else "/v1/state?since=$since"
                // Lumo holds the answer up to 25 s while nothing changes.
                val r = client.request(pairing, "GET", target, readTimeoutMs = 40_000)
                if (r.code == 200) {
                    val s = LumoState.parse(r.json)
                    val previous = _state.value
                    since = s.version
                    _state.value = s
                    _link.value = Link.Online
                    backoff = 1_000L
                    Notifier.update(app, previous, s, inFront)
                } else {
                    delay(backoff)
                }
            } catch (e: CancellationException) {
                throw e
            } catch (e: RejectedException) {
                _link.value = Link.Rejected
                since = -1
                delay(15_000)
            } catch (e: Exception) {
                _link.value = Link.Offline
                since = -1
                delay(backoff)
                backoff = (backoff * 2).coerceAtMost(30_000L)
            }
        }
    }

    /**
     * Answers a request: allow, always, deny, terminal, keepPlanning (with
     * feedback) or answer (with answers: question → label or labels).
     */
    suspend fun act(requestId: String, action: String, extra: JSONObject.() -> Unit = {}): Boolean {
        val pairing = _pairing.value ?: return false
        val body = JSONObject().apply { put("action", action); extra() }.toString()
        return try {
            val ok = client.request(pairing, "POST", "/v1/requests/$requestId", body).code == 200
            if (ok) {
                Notifier.cancelRequest(app, requestId)
                // Show it gone at once; the next state confirms.
                _state.value = _state.value?.let { s -> s.copy(requests = s.requests.filter { it.id != requestId }) }
            }
            ok
        } catch (e: CancellationException) {
            throw e
        } catch (e: Exception) {
            false
        }
    }

    suspend fun dismiss(sessionId: String): Boolean {
        val pairing = _pairing.value ?: return false
        return runCatching {
            client.request(pairing, "POST", "/v1/sessions/${java.net.URLEncoder.encode(sessionId, "UTF-8")}/dismiss").code == 200
        }.getOrDefault(false)
    }

    /** Checks a freshly scanned pairing before keeping it. */
    suspend fun hello(pairing: Pairing): Result<String> = runCatching {
        var current = pairing
        val probe = LumoClient { current = it }
        val r = probe.request(pairing, "GET", "/v1/hello")
        if (r.code != 200) throw IllegalStateException("HTTP ${r.code}")
        pair(current)
        r.json.optString("name", pairing.name)
    }

    fun launch(block: suspend CoroutineScope.() -> Unit) = scope.launch(block = block)
}
