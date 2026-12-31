package io.github.mobenlamine.lumo.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class MarkdownTest {
    @Test
    fun readsTheBlocksAgentsWrite() {
        val b = Markdown.blocks(
            """
            # Plan
            First I **read** the code,
            then I change it.

            1. Add `Crypto.kt`
            - Wire it
              - deeper
            > careful
            ```kotlin
            val x = 1
            ```
            ---
            """.trimIndent()
        )
        assertEquals(Markdown.Block.Heading(1, "Plan"), b[0])
        assertEquals(Markdown.Block.Paragraph("First I **read** the code, then I change it."), b[1])
        assertEquals(Markdown.Block.Item("1.", "Add `Crypto.kt`", 0), b[2])
        assertEquals(Markdown.Block.Item("•", "Wire it", 0), b[3])
        assertEquals(Markdown.Block.Item("•", "deeper", 1), b[4])
        assertEquals(Markdown.Block.Quote("careful"), b[5])
        assertEquals(Markdown.Block.Code("val x = 1", "kotlin"), b[6])
        assertEquals(Markdown.Block.Rule, b[7])
    }

    @Test
    fun readsMarksInsideALine() {
        val s = Markdown.spans("a **b** *c* `d` [e](https://x.y) snake_case_name")
        assertTrue(s.any { it.text == "b" && it.bold })
        assertTrue(s.any { it.text == "c" && it.italic })
        assertTrue(s.any { it.text == "d" && it.code })
        assertTrue(s.any { it.text == "e" && it.link == "https://x.y" })
        assertEquals("a b c d e snake_case_name", s.joinToString("") { it.text })
    }

    @Test
    fun plainDropsTheMarks() {
        assertEquals("Plan\n• Do it", Markdown.plain("## Plan\n- Do **it**"))
    }
}
