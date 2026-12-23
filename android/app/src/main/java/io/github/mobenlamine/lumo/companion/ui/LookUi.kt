package io.github.mobenlamine.lumo.companion.ui

import androidx.compose.animation.animateContentSize
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.clipToBounds
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.compositeOver
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlin.math.PI
import kotlin.math.cos
import kotlin.math.sin

// What gives each theme its character on the phone: what lies behind the screen,
// its cards, Lumo's place at the top and the bar at the bottom.

// ---------------------------------------------------------------- the frame

/** The whole screen: the theme's background, or the console's plastic around its screen. */
@Composable
fun LookFrame(skin: Skin, safe: Modifier, content: @Composable BoxScope.() -> Unit) {
    if (skin.console) {
        Box(Modifier.fillMaxSize().background(skin.shell)) {
            Box(
                safe.fillMaxSize().padding(6.dp)
                    .clip(RoundedCornerShape(12.dp, 12.dp, 30.dp, 12.dp)).background(lerp(skin.shell, Color.Black, 0.75f))
                    .padding(6.dp).clip(RoundedCornerShape(4.dp, 4.dp, 24.dp, 4.dp)).background(skin.bg)
                    .drawBehind { grid(skin.line.copy(alpha = 0.14f), 4.dp.toPx()) },
                content = content,
            )
        }
    } else {
        Box(Modifier.fillMaxSize().background(Brush.verticalGradient(listOf(skin.bg, skin.bg2))).drawBehind { backdrop(skin) }) {
            Box(safe.fillMaxSize(), content = content)
        }
    }
}

private fun DrawScope.backdrop(skin: Skin) {
    when (skin.side.pattern) {
        // The night light: a warm glow that falls on the page.
        "light" -> {
            val glow = if (skin.dark) skin.warn else skin.accent
            val at = Offset(size.width * 0.5f, 0f)
            val reach = size.width * 1.1f
            drawCircle(Brush.radialGradient(listOf(glow.copy(alpha = if (skin.dark) 0.24f else 0.16f), Color.Transparent), at, reach), reach, at)
        }
        "grid" -> grid(skin.line.copy(alpha = 0.35f), 28.dp.toPx())
    }
}

private fun DrawScope.grid(color: Color, step: Float) {
    var x = step
    while (x < size.width) { drawLine(color, Offset(x, 0f), Offset(x, size.height)); x += step }
    var y = step
    while (y < size.height) { drawLine(color, Offset(0f, y), Offset(size.width, y)); y += step }
}

/** The eight-pointed star of the zellige. */
private fun star(at: Offset, r: Float) = Path().apply {
    for (i in 0 until 16) {
        val a = PI * i / 8
        val d = if (i % 2 == 0) r else r * 0.765f
        val x = at.x + (d * cos(a)).toFloat()
        val y = at.y + (d * sin(a)).toFloat()
        if (i == 0) moveTo(x, y) else lineTo(x, y)
    }
    close()
}

/** Stars and the crosses between them, quiet enough for a title to stand on. */
private fun DrawScope.zellige(tile: Color, joint: Color, cell: Float) {
    val stroke = Stroke(1.5.dp.toPx())
    var y = 0f
    var row = 0
    while (y < size.height + cell) {
        var x = if (row % 2 == 0) 0f else cell / 2
        while (x < size.width + cell) {
            drawPath(star(Offset(x, y), cell * 0.5f), joint, style = stroke)
            drawPath(star(Offset(x, y), cell * 0.26f), tile)
            x += cell
        }
        y += cell / 2
        row++
    }
}

// ---------------------------------------------------------------- titles and cards

/** The line at the top of a page: on tiles for Zellige, in a bar on the console, bare elsewhere. */
@Composable
fun LookHeader(modifier: Modifier = Modifier, skin: Skin = Palette.skin, content: @Composable RowScope.(text: Color, dim: Color) -> Unit) {
    if (skin.side.pattern == "zellige") {
        val ground = lerp(skin.shell, Color(0xFF05070D), 0.8f)
        val tile = lerp(skin.shell, Color(0xFF05070D), 0.35f)
        Row(
            modifier.fillMaxWidth().clip(skin.cardShape).background(ground)
                .drawBehind { zellige(tile.copy(alpha = 0.55f), tile.copy(alpha = 0.35f), 56.dp.toPx()) }
                .padding(horizontal = 14.dp, vertical = 12.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) { content(Color.White, Color(0xFFE4E9F7)) }
    } else if (skin.console) {
        Row(
            modifier.fillMaxWidth().clip(skin.cardShape).background(skin.text).padding(horizontal = 12.dp, vertical = 6.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) { content(skin.bg, skin.bg) }
    } else {
        Row(modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) { content(skin.text, skin.dim) }
    }
}

/** A card in the theme's shape; [status] tints it in a theme that tints its cards. */
@Composable
fun LookCard(
    modifier: Modifier = Modifier, status: String? = null, border: Color? = null, skin: Skin = Palette.skin,
    content: @Composable ColumnScope.() -> Unit,
) {
    val edge = border ?: skin.line.takeIf { skin.side.outline > 0 }
    Card(
        colors = CardDefaults.cardColors(containerColor = if (status != null) skin.tone(status) else skin.card, contentColor = skin.text),
        shape = skin.cardShape,
        border = edge?.let { BorderStroke(skin.side.outline.coerceAtLeast(1).dp, it) },
        modifier = modifier,
        content = content,
    )
}

// ---------------------------------------------------------------- Lumo's place

/** What to write with on Lumo's place, which some themes keep dark in the light. */
class HeroInk(val ground: Color, val text: Color, val dim: Color, val line: Color)

/**
 * Lumo and what he is on now. The island, as on the computer, for Classic; a glow,
 * a landscape, a display or planets for the others. [planets] is one colour per session.
 */
@Composable
fun LookHero(
    mood: String, waiting: Boolean, glow: Color, planets: List<Color>, skin: Skin = Palette.skin,
    usage: (@Composable (HeroInk) -> Unit)? = null, words: @Composable ColumnScope.(HeroInk) -> Unit,
) {
    val side = skin.side
    val still = HeroInk(skin.card, skin.text, skin.dim, skin.line)
    when {
        side.pattern == "light" -> {
            val pulse by rememberInfiniteTransition(label = "lamp").animateFloat(
                0.22f, if (waiting) 0.5f else 0.32f, infiniteRepeatable(tween(if (waiting) 900 else 2600), RepeatMode.Reverse), label = "light",
            )
            Column(Modifier.fillMaxWidth().padding(vertical = 8.dp)) {
                Box(contentAlignment = Alignment.Center, modifier = Modifier.drawBehind {
                    val reach = size.minDimension * 1.1f
                    drawCircle(Brush.radialGradient(listOf(glow.copy(alpha = pulse), Color.Transparent), center, reach), reach)
                }) { LumoBot(mood, 112.dp) }
                Spacer(Modifier.height(8.dp))
                val ink = HeroInk(skin.bg, skin.text, skin.dim, skin.line)
                Column(Modifier.fillMaxWidth().animateContentSize()) {
                    words(ink)
                    Usage(usage, ink)
                }
            }
        }
        side.nav == "orbit" -> Column(Modifier.fillMaxWidth().animateContentSize()) {
            Box(Modifier.fillMaxWidth().height(228.dp).clipToBounds().drawBehind { orbits(skin, glow, planets) }, contentAlignment = Alignment.Center) {
                LumoBot(mood, 88.dp)
            }
            LookCard(Modifier.fillMaxWidth(), skin = skin) {
                Column(Modifier.padding(18.dp)) {
                    words(still)
                    Usage(usage, still)
                }
            }
        }
        skin.console -> LookCard(Modifier.fillMaxWidth(), border = skin.text, skin = skin) {
            Box(Modifier.fillMaxWidth().height(108.dp).drawBehind { dunes(skin) }, contentAlignment = Alignment.BottomStart) {
                Box(Modifier.padding(start = 26.dp, bottom = 8.dp)) { LumoBot(mood, 84.dp) }
            }
            Column(Modifier.animateContentSize().padding(14.dp)) {
                words(still)
                Usage(usage, still)
            }
        }
        else -> {
            val island = side.frame == "notch"
            // A display on the synthesizer, a deep green card on the expense tracker.
            val ink = when {
                island -> HeroInk(Color(0xFF111117), Color(0xFFF3F3F7), Color(0xFF9C9CAA), Color(0xFF26262E))
                side.nav == "keys" -> HeroInk(skin.shell, skin.onShell, lerp(skin.onShell, skin.shell, 0.28f), skin.onShell.copy(alpha = 0.16f))
                side.nav == "dock" -> {
                    val deep = generateSequence(skin.good) { lerp(it, Color.Black, 0.1f) }.first { it.luma() < 0.09f }
                    HeroInk(deep, Color.White, Color(0xFFE0EBE7), Color.White.copy(alpha = 0.24f))
                }
                else -> {
                    val status = if (waiting) "waiting" else if (mood == "working" || mood == "sad") (if (mood == "sad") "error" else "working") else "idle"
                    HeroInk(skin.tone(status), skin.text, skin.dim, skin.line)
                }
            }
            val shape = if (island) RoundedCornerShape(34.dp) else skin.cardShape
            val pulse by rememberInfiniteTransition(label = "island").animateFloat(
                0.25f, if (waiting) 0.8f else 0.4f, infiniteRepeatable(tween(if (waiting) 700 else 2000), RepeatMode.Reverse), label = "edge",
            )
            val edge = if (island || waiting) glow.copy(alpha = pulse) else if (side.outline > 0 && side.nav != "dock") skin.line else Color.Transparent
            Column(
                Modifier.fillMaxWidth()
                    .then(if (island) Modifier.shadow(18.dp, shape, ambientColor = glow, spotColor = glow) else Modifier)
                    .clip(shape)
                    .background(
                        if (island) Brush.verticalGradient(listOf(ink.ground, Color(0xFF050507)))
                        else if (side.nav == "dock") Brush.linearGradient(listOf(ink.ground, lerp(ink.ground, Color.Black, 0.45f)))
                        else Brush.verticalGradient(listOf(ink.ground, ink.ground))
                    )
                    .border(side.outline.coerceAtLeast(1).dp, edge, shape)
                    .animateContentSize()
                    .padding(horizontal = 18.dp, vertical = 16.dp)
            ) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    LumoBot(mood, 92.dp)
                    Spacer(Modifier.width(12.dp))
                    Column(Modifier.weight(1f)) { words(ink) }
                }
                Usage(usage, ink)
            }
        }
    }
}

private fun Color.luma() = 0.2126f * red * red + 0.7152f * green * green + 0.0722f * blue * blue

@Composable
private fun Usage(usage: (@Composable (HeroInk) -> Unit)?, ink: HeroInk) {
    if (usage == null) return
    Spacer(Modifier.height(14.dp))
    HorizontalDivider(color = ink.line)
    Spacer(Modifier.height(14.dp))
    usage(ink)
}

/** Lumo is the sun; each session goes around him on its own path. */
private fun DrawScope.orbits(skin: Skin, glow: Color, planets: List<Color>) {
    val first = 62.dp.toPx()
    val step = 21.dp.toPx()
    drawCircle(Brush.radialGradient(listOf(glow.copy(alpha = 0.4f), Color.Transparent), center, first * 1.3f), first * 1.3f)
    for (i in 0 until 3) {
        val r = first + i * step
        drawCircle(skin.line, r, style = Stroke(1.dp.toPx()))
        val tone = planets.getOrNull(i) ?: continue
        val from = -70f + i * 110f
        drawArc(
            tone, from, 130f, false, Offset(center.x - r, center.y - r), Size(r * 2, r * 2),
            style = Stroke(3.dp.toPx(), cap = StrokeCap.Round),
        )
        val a = Math.toRadians((from + 130f).toDouble())
        drawCircle(tone, 7.dp.toPx(), Offset(center.x + r * cos(a).toFloat(), center.y + r * sin(a).toFloat()))
    }
}

/** The console's landscape, in blocks. */
private fun DrawScope.dunes(skin: Skin) {
    drawRect(lerp(skin.control, skin.accent, 0.35f))
    val px = 6.dp.toPx()
    val columns = (size.width / px).toInt() + 1
    for (i in 0..columns) {
        val t = i.toFloat() / columns
        val far = (5 + 4 * sin(t * 9 + 4.2f)).toInt().coerceAtLeast(1)
        val near = (3 + 1.6f * sin(t * 17)).toInt()
        fun bar(h: Int, c: Color) = drawRect(c, Offset(i * px, size.height - h * px), Size(px + 1, h * px))
        bar(far, lerp(skin.accent, Color.Black, 0.25f))
        bar(near.coerceIn(1, 4), lerp(skin.accent, Color.Black, 0.72f))
    }
}

// ---------------------------------------------------------------- the bar at the bottom

/** The pages, in the order of the bar. */
enum class NavIcon { Agents, Computer, History, Settings }

/** The bar at the bottom, in the theme's own way. Without [onSelect] it is only a picture. */
@Composable
fun LookNav(labels: List<String>, selected: Int, skin: Skin = Palette.skin, onSelect: ((Int) -> Unit)? = null) {
    val side = skin.side

    /** One page: at least 48 dp to touch, whatever it looks like. */
    @Composable
    fun RowScope.Tap(i: Int, modifier: Modifier = Modifier, content: @Composable BoxScope.() -> Unit) = Box(
        Modifier.weight(1f).heightIn(min = 56.dp).then(modifier)
            .then(if (onSelect != null) Modifier.selectable(selected == i, role = Role.Tab) { onSelect(i) } else Modifier),
        contentAlignment = Alignment.Center, content = content,
    )

    @Composable
    fun Label(i: Int, color: Color) = Text(
        labels[i], color = color, fontSize = 12.sp, lineHeight = 16.sp, maxLines = 1, overflow = TextOverflow.Ellipsis, softWrap = false,
        fontWeight = if (selected == i) FontWeight.Bold else FontWeight.Medium, fontFamily = skin.fonts.body,
    )

    @Composable
    fun Face(i: Int, icon: Color, label: Color) = Column(horizontalAlignment = Alignment.CenterHorizontally, modifier = Modifier.padding(4.dp)) {
        NavGlyph(NavIcon.entries[i], icon)
        Spacer(Modifier.height(3.dp))
        Label(i, label)
    }

    val group = if (onSelect != null) Modifier.fillMaxWidth().selectableGroup() else Modifier.fillMaxWidth()
    when (side.nav) {
        "words" -> Row(group.padding(horizontal = 12.dp)) {
            for (i in labels.indices) Tap(i, Modifier.drawBehind {
                if (i == selected) drawCircle(Brush.radialGradient(listOf(skin.accent.copy(alpha = 0.2f), Color.Transparent), center, size.height), size.height)
            }) {
                Text(
                    labels[i], fontSize = 15.sp, maxLines = 1, overflow = TextOverflow.Ellipsis, fontFamily = skin.fonts.head,
                    color = if (i != selected) skin.dim else if (skin.dark) skin.text else skin.accent,
                    fontWeight = if (i == selected) FontWeight.Bold else FontWeight.Normal,
                )
            }
        }
        "stars" -> Row(group.padding(6.dp), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            for (i in labels.indices) {
                val on = i == selected
                Tap(i, Modifier.heightIn(min = 64.dp).clip(skin.cardShape).background(if (on) skin.shell else skin.card)) {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        Box(Modifier.size(34.dp).drawBehind { if (on) drawPath(star(center, size.minDimension / 2), skin.onShell) }, contentAlignment = Alignment.Center) {
                            NavGlyph(NavIcon.entries[i], if (on) skin.shell else skin.text, if (on) 18 else 22)
                        }
                        Label(i, if (on) skin.onShell else skin.text)
                    }
                }
            }
        }
        "tabs" -> Row(group.background(skin.text)) {
            for (i in labels.indices) Tap(i, if (i == selected) Modifier.background(skin.fill) else Modifier) {
                Text(
                    labels[i], color = if (i == selected) skin.onFill else skin.bg, fontSize = 15.sp, maxLines = 1,
                    overflow = TextOverflow.Ellipsis, fontFamily = skin.fonts.head, fontWeight = FontWeight.Bold,
                )
            }
        }
        "side" -> Column(Modifier.background(skin.card)) {
            HorizontalDivider(color = skin.line)
            Row(group.padding(horizontal = 12.dp, vertical = 6.dp), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                for (i in labels.indices) {
                    val on = i == selected
                    Tap(i, Modifier.clip(RoundedCornerShape(8.dp)).background(if (on) skin.accent.copy(alpha = 0.12f) else Color.Transparent)) {
                        Face(i, if (on) skin.accent else skin.text, skin.text)
                        if (on) Box(Modifier.align(Alignment.BottomCenter).size(18.dp, 3.dp).clip(CircleShape).background(skin.accent))
                    }
                }
            }
        }
        "dock" -> Bar(skin, RoundedCornerShape(20.dp), group) {
            for (i in labels.indices) {
                val on = i == selected
                Tap(i, Modifier.clip(RoundedCornerShape(16.dp)).background(if (on) skin.accent.copy(alpha = 0.18f) else Color.Transparent)) {
                    Face(i, if (on) skin.accent else skin.dim, if (on) skin.text else skin.dim)
                }
            }
        }
        "line" -> Row(
            group.background(skin.shell).drawBehind {
                val y = 26.dp.toPx()
                drawLine(skin.fill, Offset(size.width / (2 * labels.size), y), Offset(size.width * (1 - 0.5f / labels.size), y), 6.dp.toPx())
            },
        ) {
            for (i in labels.indices) Tap(i, Modifier.heightIn(min = 72.dp)) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    val on = i == selected
                    Box(
                        Modifier.size(38.dp).clip(CircleShape).background(if (on) skin.onShell else skin.shell)
                            .border(3.dp, if (on) skin.warn.on(skin.shell) else skin.onShell, CircleShape),
                        contentAlignment = Alignment.Center,
                    ) { NavGlyph(NavIcon.entries[i], if (on) skin.shell else skin.onShell, 20) }
                    Spacer(Modifier.height(3.dp))
                    Label(i, skin.onShell)
                }
            }
        }
        "keys" -> Row(group.padding(12.dp, 6.dp, 12.dp, 10.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            for (i in labels.indices) {
                val on = i == selected
                val key = if (on) skin.fill else skin.control
                val shape = RoundedCornerShape(8.dp)
                // The key's side shows under it; the pressed one is lower.
                Tap(i, Modifier.clip(shape).background(lerp(key, Color.Black, 0.32f)).padding(bottom = if (on) 2.dp else 5.dp).clip(shape).background(key)) {
                    val ink = if (on) skin.onFill else skin.text.on(skin.control)
                    Face(i, ink, ink)
                }
            }
        }
        "orbit" -> Row(
            group.drawBehind {
                drawPath(Path().apply {
                    moveTo(0f, size.height * 0.16f)
                    cubicTo(size.width * 0.3f, size.height * 0.56f, size.width * 0.7f, size.height * 0.56f, size.width, size.height * 0.16f)
                }, skin.line, style = Stroke(2.dp.toPx()))
            },
        ) {
            for (i in labels.indices) Tap(i, Modifier.heightIn(min = 84.dp)) {
                val on = i == selected
                Column(horizontalAlignment = Alignment.CenterHorizontally, modifier = Modifier.offset(y = if (i in 1 until labels.lastIndex) 4.dp else (-4).dp)) {
                    Box(
                        Modifier.size(44.dp).then(
                            if (on) Modifier.clip(CircleShape).background(Brush.radialGradient(listOf(lerp(skin.fill, Color.White, 0.3f), skin.fill)))
                            else Modifier.padding(3.dp).clip(CircleShape).background(skin.card).border(1.dp, skin.line, CircleShape)
                        ),
                        contentAlignment = Alignment.Center,
                    ) { NavGlyph(NavIcon.entries[i], if (on) skin.onFill else skin.text, 20) }
                    Label(i, if (on) skin.text else skin.dim)
                }
            }
        }
        else -> if (skin.glass) Bar(skin, RoundedCornerShape(50), group) {
            for (i in labels.indices) {
                val on = i == selected
                val pill = if (skin.dark) skin.text else skin.fill
                val ink = if (skin.dark) skin.bg else skin.onFill
                Tap(i, Modifier.clip(RoundedCornerShape(50)).background(if (on) pill else Color.Transparent)) {
                    Face(i, if (on) ink else skin.text, if (on) ink else skin.text)
                }
            }
        } else Row(group.padding(horizontal = 12.dp, vertical = 4.dp)) {
            for (i in labels.indices) {
                val on = i == selected
                Tap(i, Modifier.clip(RoundedCornerShape(16.dp))) {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        Box(
                            Modifier.size(56.dp, 30.dp).clip(CircleShape).background(if (on) skin.accent.copy(alpha = 0.2f) else Color.Transparent),
                            contentAlignment = Alignment.Center,
                        ) { NavGlyph(NavIcon.entries[i], if (on) skin.accent else skin.dim) }
                        Label(i, if (on) skin.text else skin.dim)
                    }
                }
            }
        }
    }
}

/** A bar that floats above the edge: Tahoe's glass, the expense tracker's dock. */
@Composable
private fun Bar(skin: Skin, shape: RoundedCornerShape, group: Modifier, content: @Composable RowScope.() -> Unit) {
    Box(Modifier.fillMaxWidth().padding(16.dp, 6.dp, 16.dp, 10.dp), contentAlignment = Alignment.Center) {
        Row(
            group.shadow(if (skin.dark) 0.dp else 6.dp, shape).clip(shape).background(skin.card)
                .border(1.dp, skin.line, shape).padding(5.dp),
            content = content,
        )
    }
}

@Composable
private fun NavGlyph(icon: NavIcon, color: Color, size: Int = 22) = Canvas(Modifier.size(size.dp)) {
    val u = this.size.width / 24
    val s = Stroke(1.9f * u, cap = StrokeCap.Round)
    fun line(x1: Float, y1: Float, x2: Float, y2: Float) = drawLine(color, Offset(x1 * u, y1 * u), Offset(x2 * u, y2 * u), 1.9f * u, StrokeCap.Round)
    when (icon) {
        // A little robot.
        NavIcon.Agents -> {
            drawRoundRect(color, Offset(4 * u, 8 * u), Size(16 * u, 12 * u), CornerRadius(3 * u), style = s)
            line(12f, 8f, 12f, 4.5f); line(9.2f, 12.8f, 9.2f, 15f); line(14.8f, 12.8f, 14.8f, 15f)
            line(1.8f, 13f, 1.8f, 15f); line(22.2f, 13f, 22.2f, 15f)
        }
        NavIcon.Computer -> {
            drawRoundRect(color, Offset(3 * u, 4.5f * u), Size(18 * u, 12 * u), CornerRadius(2.5f * u), style = s)
            line(12f, 16.5f, 12f, 20f); line(8f, 20f, 16f, 20f)
        }
        NavIcon.History -> {
            drawRoundRect(color, Offset(4 * u, 5 * u), Size(16 * u, 15.5f * u), CornerRadius(2.5f * u), style = s)
            line(4.5f, 10f, 19.5f, 10f); line(8.5f, 3f, 8.5f, 6.5f); line(15.5f, 3f, 15.5f, 6.5f); line(8f, 15f, 12f, 15f)
        }
        NavIcon.Settings -> {
            drawCircle(color, 6.4f * u, style = s)
            drawCircle(color, 2.3f * u, style = s)
            for (i in 0 until 8) {
                val a = PI * i / 4
                val x = cos(a).toFloat()
                val y = sin(a).toFloat()
                line(12 + 7.4f * x, 12 + 7.4f * y, 12 + 9.8f * x, 12 + 9.8f * y)
            }
        }
    }
}

// ---------------------------------------------------------------- the gallery

/** A theme in small, drawn with the very pieces the app is made of. */
@Composable
fun LookMini(skin: Skin, modifier: Modifier = Modifier) {
    val density = LocalDensity.current
    Box(modifier.clearAndSetSemantics {}) {
        CompositionLocalProvider(LocalDensity provides Density(density.density * 0.38f, 1f)) {
            LookFrame(skin, Modifier) {
                Column(Modifier.fillMaxSize()) {
                    Column(Modifier.weight(1f).clipToBounds().padding(14.dp), verticalArrangement = Arrangement.spacedBy(skin.gap)) {
                        LookHeader(skin = skin) { text, dim ->
                            LumoBot("idle", 64.dp)
                            Spacer(Modifier.width(12.dp))
                            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) { Written(text, 120, 12); Written(dim, 70, 8) }
                        }
                        LookCard(Modifier.fillMaxWidth(), "waiting", skin.warn.copy(alpha = 0.6f), skin) {
                            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                                Written(skin.text, 150, 12)
                                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                    Box(Modifier.size(96.dp, 36.dp).clip(skin.buttonShape).background(skin.allow))
                                    Box(Modifier.size(80.dp, 36.dp).clip(skin.buttonShape).background(skin.control.compositeOver(skin.card)).border(1.dp, skin.line, skin.buttonShape))
                                }
                            }
                        }
                        for (status in listOf("working", "done")) LookCard(Modifier.fillMaxWidth(), status, skin = skin) {
                            Row(Modifier.padding(14.dp), verticalAlignment = Alignment.CenterVertically) {
                                Box(Modifier.size(12.dp).clip(CircleShape).background(skin.status(status)))
                                Spacer(Modifier.width(12.dp))
                                Column(verticalArrangement = Arrangement.spacedBy(7.dp)) { Written(skin.text, 90, 10); Written(skin.dim, 140, 7) }
                            }
                        }
                    }
                    LookNav(listOf("———", "———", "———", "———"), 0, skin)
                }
            }
        }
    }
}

/** A line of writing, seen from afar. */
@Composable
private fun Written(color: Color, width: Int, height: Int) = Box(Modifier.size(width.dp, height.dp).background(color.copy(alpha = 0.85f)))
