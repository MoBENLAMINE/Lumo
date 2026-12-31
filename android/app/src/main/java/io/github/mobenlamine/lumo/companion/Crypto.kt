package io.github.mobenlamine.lumo.companion

import java.security.SecureRandom
import javax.crypto.Cipher
import javax.crypto.Mac
import javax.crypto.spec.IvParameterSpec
import javax.crypto.spec.SecretKeySpec

/**
 * What travels between the phone and Lumo is sealed with ChaCha20-Poly1305
 * (RFC 8439), under a key derived from the paired secret. A box is
 * nonce (12) + ciphertext + tag (16); the additional data binds it to its request.
 */
object Crypto {
    private val random = SecureRandom()

    fun key(secret: ByteArray): ByteArray {
        val mac = Mac.getInstance("HmacSHA256")
        mac.init(SecretKeySpec(secret, "HmacSHA256"))
        return mac.doFinal("lumo-enc-v1".toByteArray())
    }

    fun seal(key: ByteArray, plain: ByteArray, aad: ByteArray, nonce: ByteArray? = null): ByteArray {
        val n = nonce ?: ByteArray(12).also(random::nextBytes)
        val c = cipher()
        c.init(Cipher.ENCRYPT_MODE, SecretKeySpec(key, "ChaCha20"), IvParameterSpec(n))
        c.updateAAD(aad)
        return n + c.doFinal(plain)
    }

    /** The plain text, or null if the box was tampered with or isn't ours. */
    fun open(key: ByteArray, box: ByteArray, aad: ByteArray): ByteArray? {
        if (box.size < 28) return null
        return try {
            val c = cipher()
            c.init(Cipher.DECRYPT_MODE, SecretKeySpec(key, "ChaCha20"), IvParameterSpec(box, 0, 12))
            c.updateAAD(aad)
            c.doFinal(box, 12, box.size - 12)
        } catch (_: Exception) {
            null
        }
    }

    // Android (Conscrypt) and desktop Java spell it differently.
    private fun cipher(): Cipher = try {
        Cipher.getInstance("ChaCha20/Poly1305/NoPadding")
    } catch (_: Exception) {
        Cipher.getInstance("ChaCha20-Poly1305")
    }
}
