package io.github.mobenlamine.lumo.companion

/**
 * Just enough Markdown for what agents write: headings, lists, quotes, code
 * blocks, and bold, italic, code and links inside a line.
 */
object Markdown {
    sealed interface Block {
        data class Heading(val level: Int, val text: String) : Block
        data class Item(val marker: String, val text: String, val depth: Int) : Block
        data class Code(val text: String, val language: String) : Block
        data class Quote(val text: String) : Block
        data class Paragraph(val text: String) : Block
        data object Rule : Block
    }

    /** A piece of a line: plain, **bold**, *italic*, `code`, or a link's text. */
    data class Span(val text: String, val bold: Boolean = false, val italic: Boolean = false, val code: Boolean = false, val link: String? = null)

    private val heading = Regex("""^(#{1,6})\s+(.*)$""")
    private val bullet = Regex("""^(\s*)([-*+]|\d+[.)])\s+(.*)$""")
    private val rule = Regex("""^\s*([-*_])(\s*\1){2,}\s*$""")

    fun blocks(source: String): List<Block> {
        val out = mutableListOf<Block>()
        val para = StringBuilder()
        fun flush() {
            if (para.isNotBlank()) out += Block.Paragraph(para.toString().trim())
            para.clear()
        }
        val lines = source.replace("\r\n", "\n").lines()
        var i = 0
        while (i < lines.size) {
            val line = lines[i]
            val trimmed = line.trimStart()
            when {
                trimmed.startsWith("```") || trimmed.startsWith("~~~") -> {
                    flush()
                    val fence = trimmed.take(3)
                    val language = trimmed.drop(3).trim()
                    val code = StringBuilder()
                    i++
                    while (i < lines.size && !lines[i].trimStart().startsWith(fence)) {
                        if (code.isNotEmpty()) code.append('\n')
                        code.append(lines[i])
                        i++
                    }
                    out += Block.Code(code.toString(), language)
                }
                line.isBlank() -> flush()
                rule.matches(line) -> { flush(); out += Block.Rule }
                heading.matches(trimmed) -> {
                    flush()
                    val m = heading.find(trimmed)!!
                    out += Block.Heading(m.groupValues[1].length, m.groupValues[2].trim().trimEnd('#').trim())
                }
                bullet.matches(line) -> {
                    flush()
                    val m = bullet.find(line)!!
                    val marker = m.groupValues[2].let { if (it[0].isDigit()) it.trimEnd(')', '.') + "." else "•" }
                    out += Block.Item(marker, m.groupValues[3], m.groupValues[1].replace("\t", "  ").length / 2)
                }
                trimmed.startsWith(">") -> {
                    flush()
                    out += Block.Quote(trimmed.removePrefix(">").trim())
                }
                else -> {
                    if (para.isNotEmpty()) para.append(' ')
                    para.append(line.trim())
                }
            }
            i++
        }
        flush()
        return out
    }

    private val inline = Regex("""`([^`]+)`|\*\*(.+?)\*\*|__(.+?)__|\*([^*\s][^*]*?)\*|(?<![\w])_([^_\s][^_]*?)_(?![\w])|\[([^\]]+)]\(([^)\s]+)\)""")

    fun spans(text: String): List<Span> {
        val out = mutableListOf<Span>()
        var at = 0
        for (m in inline.findAll(text)) {
            if (m.range.first > at) out += Span(text.substring(at, m.range.first))
            val g = m.groupValues
            out += when {
                g[1].isNotEmpty() -> Span(g[1], code = true)
                g[2].isNotEmpty() -> Span(g[2], bold = true)
                g[3].isNotEmpty() -> Span(g[3], bold = true)
                g[4].isNotEmpty() -> Span(g[4], italic = true)
                g[5].isNotEmpty() -> Span(g[5], italic = true)
                else -> Span(g[6], link = g[7])
            }
            at = m.range.last + 1
        }
        if (at < text.length) out += Span(text.substring(at))
        return out
    }

    /** The text without its marks, for notifications and widgets. */
    fun plain(source: String): String = blocks(source).joinToString("\n") { b ->
        when (b) {
            is Block.Heading -> line(b.text)
            is Block.Item -> "  ".repeat(b.depth) + b.marker + " " + line(b.text)
            is Block.Code -> b.text
            is Block.Quote -> line(b.text)
            is Block.Paragraph -> line(b.text)
            Block.Rule -> "—"
        }
    }

    private fun line(text: String) = spans(text).joinToString("") { it.text }
}
