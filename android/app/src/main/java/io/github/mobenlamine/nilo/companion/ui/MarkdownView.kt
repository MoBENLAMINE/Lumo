package io.github.mobenlamine.nilo.companion.ui

import androidx.compose.ui.text.style.TextDirection
import androidx.compose.ui.text.TextStyle
import androidx.compose.foundation.background
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.text.LinkAnnotation
import androidx.compose.ui.text.SpanStyle
import androidx.compose.ui.text.TextLinkStyles
import androidx.compose.ui.text.buildAnnotatedString
import androidx.compose.ui.text.font.FontStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextDecoration
import androidx.compose.ui.text.withLink
import androidx.compose.ui.text.withStyle
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.mobenlamine.nilo.companion.Markdown

/** What an agent wrote, with its headings, lists, code and emphasis drawn as such. */
@Composable
fun MarkdownText(text: String, modifier: Modifier = Modifier, color: Color = Palette.text, maxBlocks: Int = Int.MAX_VALUE) {
    val blocks = remember(text) { Markdown.blocks(text) }
    Column(modifier, verticalArrangement = Arrangement.spacedBy(6.dp)) {
        for (b in blocks.take(maxBlocks)) when (b) {
            is Markdown.Block.Heading -> Text(
                inline(b.text), color = color, fontWeight = FontWeight.Bold,
                fontSize = when (b.level) { 1 -> 19.sp; 2 -> 17.sp; else -> 15.sp },
                modifier = Modifier.padding(top = 4.dp),
            )
            is Markdown.Block.Paragraph -> Text(inline(b.text), color = color, fontSize = 14.sp, lineHeight = 20.sp)
            is Markdown.Block.Item -> Row(Modifier.padding(start = (b.depth * 14).dp)) {
                Text(b.marker, color = Palette.accent, fontSize = 14.sp, modifier = Modifier.width(if (b.marker == "•") 14.dp else 22.dp))
                Text(inline(b.text), color = color, fontSize = 14.sp, lineHeight = 20.sp)
            }
            is Markdown.Block.Quote -> Row {
                Box(Modifier.width(3.dp).height(20.dp).background(Palette.line))
                Text(inline(b.text), color = Palette.dim, fontSize = 14.sp, fontStyle = FontStyle.Italic, modifier = Modifier.padding(start = 8.dp))
            }
            is Markdown.Block.Code -> Box(
                Modifier.fillMaxWidth().clip(Palette.skin.inner(8)).background(Palette.cardHigh)
                    .horizontalScroll(rememberScrollState()).padding(10.dp)
            ) {
                Text(style = TextStyle(textDirection = TextDirection.Ltr), b.text, color = color, fontFamily = Palette.mono, fontSize = 12.sp, softWrap = false)
            }
            Markdown.Block.Rule -> HorizontalDivider(color = Palette.line)
        }
    }
}

@Composable
private fun inline(text: String): AnnotatedString {
    val codeBg = Palette.cardHigh
    val accent = Palette.accent
    val mono = Palette.mono
    return remember(text, codeBg, accent, mono) {
        buildAnnotatedString {
            for (s in Markdown.spans(text)) when {
                s.code -> withStyle(SpanStyle(fontFamily = mono, background = codeBg, fontSize = 13.sp)) { append(s.text) }
                s.link != null && (s.link.startsWith("https://") || s.link.startsWith("http://")) -> withLink(
                    LinkAnnotation.Url(s.link, TextLinkStyles(SpanStyle(color = accent, textDecoration = TextDecoration.Underline)))
                ) { append(s.text) }
                s.bold -> withStyle(SpanStyle(fontWeight = FontWeight.Bold)) { append(s.text) }
                s.italic -> withStyle(SpanStyle(fontStyle = FontStyle.Italic)) { append(s.text) }
                else -> append(s.text)
            }
        }
    }
}
