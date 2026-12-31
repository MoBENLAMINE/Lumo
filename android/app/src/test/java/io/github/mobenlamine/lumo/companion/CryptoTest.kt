package io.github.mobenlamine.lumo.companion

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class CryptoTest {
    private val secret = ByteArray(32) { 'k'.code.toByte() }
    private fun hex(b: ByteArray) = b.joinToString("") { "%02x".format(it) }

    @Test
    fun sealsLikeTheComputer() {
        // Same vector as tests/test_companion.cpp (made with Python's cryptography).
        val key = Crypto.key(secret)
        assertEquals("c5a571b3b19e3c35e80d4071f96e9665e5e8aa6f717f63ad9784299b2f116593", hex(key))
        val box = Crypto.seal(key, """{"action":"allow"}""".toByteArray(), "aad".toByteArray(), ByteArray(12) { it.toByte() })
        assertEquals("000102030405060708090a0b992ea2353e5b7cc159e622726011cb5a170a9663dc962488fc0f0e03cf92880c344f", hex(box))
        assertArrayEquals("""{"action":"allow"}""".toByteArray(), Crypto.open(key, box, "aad".toByteArray()))
    }

    @Test
    fun refusesTamperedBoxes() {
        val key = Crypto.key(secret)
        val box = Crypto.seal(key, "hello".toByteArray(), "aad".toByteArray())
        assertNull(Crypto.open(key, box, "other".toByteArray()))
        box[13] = (box[13].toInt() xor 1).toByte()
        assertNull(Crypto.open(key, box, "aad".toByteArray()))
        assertNull(Crypto.open(key, ByteArray(10), "aad".toByteArray()))
    }
}
