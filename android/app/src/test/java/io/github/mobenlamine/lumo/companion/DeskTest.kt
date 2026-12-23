package io.github.mobenlamine.lumo.companion

import io.github.mobenlamine.lumo.companion.ui.Wardrobe
import io.github.mobenlamine.lumo.companion.ui.turns
import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** What the computer's PhoneDesk says, as the phone reads it. */
class DeskTest {
    @Test
    fun anOlderLumoCannotBeDressed() {
        val s = LumoState.parse(JSONObject("""{"name": "desk"}"""))
        assertNull(s.wear)
        assertFalse(s.timers.ticking)
        assertTrue(s.pullRequests.isEmpty())
    }

    @Test
    fun readsTheClothesAndTheTimers() {
        val s = LumoState.parse(JSONObject(
            """{"wear": {"head": "auto", "worn": "headphones", "outfit": "jellaba", "finished": 7},
                "timers": {"timerEnd": 5000, "timerSet": 300, "round": 0, "named": [{"id": "1", "name": "Tea", "end": 9000}]},
                "pullRequests": {"/w": {"number": 23, "title": "Themes", "checks": "pending", "passed": 3, "total": 7}}}""",
        ))
        assertEquals(Worn("auto", "headphones", "jellaba", 7), s.wear)
        assertTrue(s.timers.timerOn)
        assertFalse(s.timers.focusOn)
        assertEquals("Tea", s.timers.named.single().name)
        assertEquals(23, s.pullRequests["/w"]!!.number)
    }

    @Test
    fun writesWhatIsLeft() {
        assertEquals("4:05", Timers.clock(245))
        assertEquals("1:02:03", Timers.clock(3723))
        assertEquals("0:00", Timers.clock(-3))
        assertEquals(1, Timers.left(1500, 1000))
        assertEquals(0, Timers.left(500, 1000))
    }

    @Test
    fun aPausedTimerIsStillOn() {
        assertTrue(Timers(timerLeft = 20, timerSet = 60).timerOn)
        assertFalse(Timers(timerLeft = 60, timerSet = 60).timerOn)
    }

    @Test
    fun anEditedCommandIsJudgedAgain() {
        val r = Request.parse(JSONObject("""{"requestId": "r", "tool": "Bash", "detail": "$ ls", "command": "ls", "risk": ""}"""))
        assertFalse(Risk.isRisky(r))
        assertTrue(Risk.isRisky(r.edited("rm -rf /")))
    }

    @Test
    fun theChatLeavesOutTheTools() {
        val c = Chat.parse(JSONObject("""{"messages": [{"role": "user", "text": "Hi"}, {"role": "tool", "text": "ls"}, {"role": "claude", "text": "Hello"}], "busy": true}"""))
        assertEquals(listOf(ChatMessage(true, "Hi"), ChatMessage(false, "Hello")), c.messages)
        assertTrue(c.busy)
    }

    @Test
    fun everyCostumeHasBothHalves() {
        for (c in Wardrobe.costumes) {
            assertTrue(c.id, Wardrobe.heads.any { it.id == c.id })
            assertTrue(c.id, Wardrobe.outfits.any { it.id == c.id })
        }
    }

    @Test
    fun cutsAConversationIntoTurns() {
        val t = turns("the end of an answer\n\n## User\n\nHi\n\n## Claude\n\nHello\n\n## not a turn\n")
        assertEquals(listOf(false to "the end of an answer", true to "Hi", false to "Hello\n\n## not a turn"), t)
    }
}
