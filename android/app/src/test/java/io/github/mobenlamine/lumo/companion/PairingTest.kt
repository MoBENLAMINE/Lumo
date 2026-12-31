package io.github.mobenlamine.lumo.companion

import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class PairingTest {
    private val secret = ByteArray(32) { 'k'.code.toByte() }

    @Test
    fun readsTheLinkLumoShows() {
        val p = Pairing.parse("lumo://pair?v=1&n=my-pc&h=192.168.1.20,10.0.0.5&p=47801&k=a2tra2tra2tra2tra2tra2tra2tra2tra2tra2tra2s")!!
        assertEquals("my-pc", p.name)
        assertEquals(listOf("192.168.1.20", "10.0.0.5"), p.hosts)
        assertEquals(47801, p.port)
        assertEquals(secret.toList(), p.secret.toList())
        // The same id the computer answers discovery with (see tests/test_companion.cpp).
        assertEquals("38f2b928ad62dc25", p.id)
    }

    @Test
    fun refusesOtherLinks() {
        assertNull(Pairing.parse("https://example.com"))
        assertNull(Pairing.parse("lumo://pair?h=1.2.3.4&p=1"))
        assertNull(Pairing.parse("lumo://pair?k=c2hvcnQ"))
        assertNull(Pairing.parse("not a link"))
    }

    @Test
    fun survivesBeingSaved() {
        val p = Pairing("pc name", listOf("192.168.1.2"), 47800, secret).withHost("192.168.1.9", 47802)
        assertEquals(p, Pairing.parse(p.toLink()))
    }

    @Test
    fun signsLikeTheComputerChecks() {
        // Same vector as tests/test_companion.cpp.
        val sig = Pairing.sign(secret, "POST", "/v1/requests/7", "1700000000000", """{"action":"allow"}""".toByteArray())
        assertEquals("53a2e0a22a1bcf206cd5643d6d4a7a46f72effe45399117eea4dfa93462a4b32", sig)
    }

    @Test
    fun readsTheState() {
        val json = JSONObject(
            """{"v":3,"now":1000,"name":"pc","mood":"alert","headline":"Run a command?","usage":{"has":true,"fiveHour":42.5},
               "sessions":[{"sessionId":"s1","project":"lumo","status":"waiting","diffs":[{"file":"a.cpp","lines":[{"t":"+","s":"x"}]}]}],
               "requests":[{"requestId":"7","kind":"question","questions":[{"question":"Which?","options":[{"label":"A"}]}]}]}"""
        )
        val s = LumoState.parse(json)
        assertEquals(3, s.version)
        assertEquals(42.5, s.usage.fiveHour, 0.0)
        assertEquals("lumo", s.sessions[0].project)
        assertEquals("+", s.sessions[0].diffs[0].lines[0].type)
        assertEquals("A", s.requests[0].questions[0].options[0].label)
    }
}
