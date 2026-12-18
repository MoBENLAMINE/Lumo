package io.github.mobenlamine.lumo.companion

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.json.JSONObject
import java.io.IOException
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.HttpURLConnection
import java.net.InetAddress
import java.net.Proxy
import java.net.SocketTimeoutException
import java.net.URL

/** The phone and the computer don't speak the same version: one of them needs an update. */
class OutdatedException(val phoneIsOld: Boolean) : IOException("Update Lumo")

/** Lumo turned the pairing down: the code changed on the computer, or the phone's clock is far off. */
class RejectedException : IOException("Lumo refused this phone")

/**
 * Talks to Lumo on the computer: signed HTTP on the local network, and a UDP
 * broadcast to find the computer again when its address changes.
 */
class LumoClient(private val onMoved: (Pairing) -> Unit) {
    class Response(val code: Int, val body: String) {
        val json: JSONObject get() = runCatching { JSONObject(body) }.getOrDefault(JSONObject())
    }

    /** The computer's clock minus ours, learned from a refusal. */
    @Volatile private var clockOffset = 0L

    /**
     * One request. Tries the address that answered last, then the others, then
     * looks for the computer on the network. A long poll passes a long [readTimeoutMs].
     */
    suspend fun request(
        pairing: Pairing,
        method: String,
        target: String,
        body: String = "",
        readTimeoutMs: Int = 10_000,
    ): Response = withContext(Dispatchers.IO) {
        val order = (listOfNotNull(pairing.host) + pairing.hosts).distinct()
        var failure: IOException? = null
        for (host in order) {
            try {
                val r = once(pairing, host, pairing.port, method, target, body, readTimeoutMs)
                if (host != pairing.host) onMoved(pairing.withHost(host))
                return@withContext r
            } catch (e: RejectedException) {
                throw e // the right computer, saying no: another address won't change that
            } catch (e: OutdatedException) {
                throw e
            } catch (e: IOException) {
                failure = e
            }
        }
        val found = discover(pairing) ?: throw (failure ?: IOException("No address for ${pairing.name}"))
        val moved = pairing.withHost(found.first, found.second)
        onMoved(moved)
        once(moved, found.first, found.second, method, target, body, readTimeoutMs)
    }

    private fun once(pairing: Pairing, host: String, port: Int, method: String, target: String, body: String, readTimeoutMs: Int): Response {
        val key = Crypto.key(pairing.secret)
        val plain = body.toByteArray(Charsets.UTF_8)
        for (attempt in 0..1) {
            val time = (System.currentTimeMillis() + clockOffset).toString()
            // The body is sealed, and the signature covers what is actually sent.
            val bytes = if (plain.isEmpty()) plain else Crypto.seal(key, plain, "$method\n$target\n$time".toByteArray())
            val sig = Pairing.sign(pairing.secret, method, target, time, bytes)
            val c = URL("http", host, port, target).openConnection(Proxy.NO_PROXY) as HttpURLConnection
            try {
                c.connectTimeout = 3_000
                c.readTimeout = readTimeoutMs
                c.requestMethod = method
                c.useCaches = false
                c.setRequestProperty("X-Lumo-Time", time)
                c.setRequestProperty("X-Lumo-Sig", sig)
                c.setRequestProperty("X-Lumo-Enc", "1")
                if (method == "POST") {
                    c.doOutput = true
                    c.setRequestProperty("Content-Type", "application/octet-stream")
                    c.setFixedLengthStreamingMode(bytes.size)
                    c.outputStream.use { it.write(bytes) }
                }
                val code = c.responseCode
                val raw = (if (code >= 400) c.errorStream else c.inputStream)?.use { it.readBytes() } ?: ByteArray(0)
                if (code == 401) {
                    // Maybe only our clock is off: Lumo says its time, and we sign again once.
                    val now = runCatching { JSONObject(String(raw)).optLong("now") }.getOrDefault(0L)
                    val offset = now - System.currentTimeMillis()
                    if (attempt == 0 && now > 0 && kotlin.math.abs(offset - clockOffset) > 60_000) {
                        clockOffset = offset
                        continue
                    }
                    throw RejectedException()
                }
                if (code == 426) throw OutdatedException(phoneIsOld = true)
                val sealed = c.contentType?.startsWith("application/octet-stream") == true
                if (!sealed) throw OutdatedException(phoneIsOld = false) // a Lumo from before encryption
                val text = Crypto.open(key, raw, sig.toByteArray()) ?: throw IOException("Unreadable answer")
                return Response(code, String(text, Charsets.UTF_8))
            } finally {
                c.disconnect()
            }
        }
        throw RejectedException()
    }

    /** Asks the network "where is Lumo <id>?"; only that computer answers. Returns its address and port. */
    private fun discover(pairing: Pairing): Pair<String, Int>? = runCatching {
        DatagramSocket().use { socket ->
            socket.broadcast = true
            socket.soTimeout = 1_200
            val ask = "lumo-discover ${pairing.id}".toByteArray()
            repeat(2) {
                socket.send(DatagramPacket(ask, ask.size, InetAddress.getByName("255.255.255.255"), DISCOVERY_PORT))
                val buffer = ByteArray(512)
                val packet = DatagramPacket(buffer, buffer.size)
                try {
                    while (true) {
                        socket.receive(packet)
                        val o = JSONObject(String(packet.data, 0, packet.length))
                        if (o.optString("id") == pairing.id && o.optInt("port") > 0)
                            return@use packet.address.hostAddress!! to o.optInt("port")
                    }
                } catch (_: SocketTimeoutException) {
                }
            }
            null
        }
    }.getOrNull()

    companion object {
        const val DISCOVERY_PORT = 47801
    }
}
