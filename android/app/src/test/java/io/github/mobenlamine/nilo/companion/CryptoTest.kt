package io.github.mobenlamine.nilo.companion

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
        assertEquals("ecf2f6305a491b172de3999e325b48c9c6d00598741b77f9a377a443a33dfbd5", hex(key))
        val box = Crypto.seal(key, """{"action":"allow"}""".toByteArray(), "aad".toByteArray(), ByteArray(12) { it.toByte() })
        assertEquals("000102030405060708090a0b7f8986a28c30835bc2989426128f9e6ac4081ef158cb890c2db7a7b9073cb5bc6952", hex(box))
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
