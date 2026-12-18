package io.github.mobenlamine.lumo.companion

import android.content.Context
import java.net.URI
import java.net.URLDecoder
import java.security.MessageDigest
import java.util.Base64
import javax.crypto.Mac
import javax.crypto.spec.SecretKeySpec

/**
 * The computer this phone is paired with, as its QR code said: its name, the
 * addresses it had, its port and the shared secret every request is signed with.
 * [host] is the address that answered last.
 */
data class Pairing(
    val name: String,
    val hosts: List<String>,
    val port: Int,
    val secret: ByteArray,
    val host: String? = null,
) {
    /** What the computer answers discovery to: a hash of the secret, never the secret. */
    val id: String
        get() = sha256("lumo-id:".toByteArray() + secret).toHex().take(16)

    fun withHost(host: String, port: Int = this.port): Pairing =
        copy(host = host, port = port, hosts = if (host in hosts) hosts else listOf(host) + hosts)

    override fun equals(other: Any?): Boolean =
        other is Pairing && name == other.name && hosts == other.hosts && port == other.port &&
            secret.contentEquals(other.secret) && host == other.host

    override fun hashCode(): Int = secret.contentHashCode()

    fun toLink(): String = buildString {
        append("lumo://pair?v=1&n=").append(java.net.URLEncoder.encode(name, "UTF-8"))
        append("&h=").append(hosts.joinToString(","))
        append("&p=").append(port)
        append("&k=").append(Base64.getUrlEncoder().withoutPadding().encodeToString(secret))
        host?.let { append("&last=").append(it) }
    }

    companion object {
        const val DEFAULT_PORT = 47800

        /** Reads a lumo://pair link; null if it isn't one. */
        fun parse(link: String): Pairing? {
            val uri = runCatching { URI(link.trim()) }.getOrNull() ?: return null
            if (uri.scheme != "lumo" || uri.host != "pair") return null
            val query = (uri.rawQuery ?: return null).split('&').mapNotNull {
                val eq = it.indexOf('=')
                if (eq <= 0) null else it.substring(0, eq) to URLDecoder.decode(it.substring(eq + 1), "UTF-8")
            }.toMap()
            val secret = runCatching { Base64.getUrlDecoder().decode(query["k"] ?: return null) }.getOrNull() ?: return null
            if (secret.size < 32) return null
            val hosts = query["h"].orEmpty().split(',').map { it.trim() }.filter { it.isNotEmpty() }
            val port = query["p"]?.toIntOrNull()?.takeIf { it in 1..65535 } ?: DEFAULT_PORT
            return Pairing(query["n"]?.takeIf { it.isNotBlank() } ?: "Lumo", hosts, port, secret, query["last"])
        }

        private const val PREFS = "pairing"

        /** Every paired computer, oldest first (and the single one of older versions). */
        fun loadAll(context: Context): List<Pairing> {
            val prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            val links = prefs.getString("links", null)?.split('\n') ?: listOfNotNull(prefs.getString("link", null))
            return links.mapNotNull(::parse).distinctBy { it.id }
        }

        fun saveAll(context: Context, pairings: List<Pairing>) {
            context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
                .putString("links", pairings.joinToString("\n") { it.toLink() })
                .remove("link")
                .apply()
        }

        /** The signature Lumo checks: HMAC-SHA256 over method, target, time and body, in hex. */
        fun sign(secret: ByteArray, method: String, target: String, time: String, body: ByteArray): String {
            val mac = Mac.getInstance("HmacSHA256")
            mac.init(SecretKeySpec(secret, "HmacSHA256"))
            mac.update("$method\n$target\n$time\n".toByteArray(Charsets.UTF_8))
            mac.update(body)
            return mac.doFinal().toHex()
        }

        private fun sha256(bytes: ByteArray): ByteArray = MessageDigest.getInstance("SHA-256").digest(bytes)
        private fun ByteArray.toHex(): String = joinToString("") { "%02x".format(it) }
    }
}
