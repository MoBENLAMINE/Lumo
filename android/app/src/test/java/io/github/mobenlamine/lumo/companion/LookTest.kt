package io.github.mobenlamine.lumo.companion

import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class LookTest {
    @Test
    fun readsTheComputersTheme() {
        val s = LumoState.parse(
            JSONObject(
                """{"v":1,"look":{"id":"zellige","dark":{"bg":"#102030","card":"#80FFFFFF","radius":9,"buttons":"soft","outline":2,"nav":"keys",
                   "toned":false,"tones":["#000001","#000002","#000003","#000004","#000005"]},"light":{"accent":"#123456"}}}"""
            )
        )
        assertEquals("zellige", s.look.id)
        val d = s.look.dark
        assertEquals(0xFF102030, d.bg)
        assertEquals("alpha comes first", 0x80FFFFFF, d.card)
        assertEquals(listOf(9, 2), listOf(d.radius, d.outline))
        assertEquals(listOf("soft", "keys", "mosaic"), listOf(d.buttons, d.nav, d.frame))
        assertEquals(false, d.toned)
        assertEquals(0xFF000005, d.tones[4])
        assertEquals("what it doesn't say is the preset's", Looks.preset("zellige").dark.text, d.text)
        assertEquals(0xFF123456, s.look.light.accent)
    }

    @Test
    fun anythingElseIsClassic() {
        for (json in listOf("""{}""", """{"look":null}""", """{"look":"zellige"}""", """{"look":[1]}""", """{"look":{"id":"no such"}}"""))
            assertEquals(json, Looks.classic, LumoState.parse(JSONObject(json)).look)
        assertEquals(Looks.classic, Look.parse("not json"))
        assertEquals(Looks.classic, Look.parse(null as String?))
        val bad = """{"look":{"id":"ligne","dark":{"bg":"red","text":7,"card":"#12345","radius":"big","nav":"spiral","toned":"yes","tones":["#000000"]},"light":3}}"""
        val ligne = Looks.preset("ligne")
        assertEquals(ligne, LumoState.parse(JSONObject(bad)).look)
        assertEquals("a size stays in its bounds", 28, Look.parse("""{"id":"ligne","dark":{"radius":900}}""").dark.radius)
    }

    @Test
    fun survivesBeingSaved() {
        for (l in Looks.all) assertEquals(l.id, l, Look.parse(l.toJson().toString()))
    }

    @Test
    fun everyThemeReads() {
        assertEquals(10, Looks.all.map { it.id }.toSet().size)
        for (l in Looks.all) for (dark in listOf(true, false)) {
            val s = l.side(dark).onScreen()
            val grounds = listOf(s.bg, s.bg2, s.card)
            for ((name, c) in listOf(
                "text" to s.text, "dim" to s.dim, "faint" to s.faint, "accent" to s.accent,
                "good" to s.good, "warn" to s.warn, "bad" to s.bad, "info" to s.info,
            )) for (g in grounds) assertTrue("${l.id} dark=$dark $name ${Tint.hex(c)} on ${Tint.hex(g)}", Tint.contrast(c, g) >= 4.5)
            for (status in listOf("working", "done", "waiting", "error", "idle"))
                for (c in listOf(s.text, s.dim)) assertTrue("${l.id} dark=$dark $status", Tint.contrast(c, s.tone(status)) >= 4.5)
            for (c in listOf(l.side(dark).accent, s.accent, s.good, s.shell)) assertTrue("${l.id} dark=$dark on ${Tint.hex(c)}", Tint.contrast(Tint.on(c), c) >= 4.5)
        }
    }
}
