package io.github.mobenlamine.nilo.companion.ui

import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.Spring
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.spring
import androidx.compose.animation.core.tween
import androidx.compose.animation.animateColorAsState
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.clickable
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.drawscope.scale
import androidx.compose.ui.graphics.drawscope.translate
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.drawscope.CanvasDrawScope
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.LayoutDirection
import androidx.compose.ui.unit.Dp
import androidx.compose.foundation.layout.size
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlin.random.Random

/**
 * Nilo as the computer draws him (qml/Mascot.qml, keep the two in step): a glossy,
 * blocky terracotta body with little nubs and four stubby legs, a soft aura, and a
 * wide dark screen for a face where the eyes and mouth are drawn in light. The mood changes that light: cyan while working,
 * amber when he needs you, arcs when happy, low slits when sad. He breathes,
 * blinks, looks around, and a tap makes him squash and wink. He wears what the
 * computer's Nilo wears ([LocalWear]); a tall hat makes him a little smaller, to fit.
 */
@Composable
fun NiloBot(mood: String, size: Dp, modifier: Modifier = Modifier, color: Color = Color(0xFFD97757), wear: Wear = LocalWear.current) {
    val head = remember(wear.head) { headPiece(wear.head) }
    val outfit = remember(wear.outfit) { outfitPiece(wear.outfit) }
    val fit = remember(head, outfit) { fit(head, outfit, 0.76f) }
    var expression by remember { mutableStateOf<String?>(null) }
    val face = expression ?: when (mood) {
        "waiting" -> "alert"
        else -> mood
    }
    val moodLight = when (face) {
        "working" -> Color(0xFF8FE3FF)
        "thinking" -> Color(0xFFC4B8FF)
        "alert" -> Color(0xFFFFC85C)
        "sad" -> Color(0xFF8FB0FF)
        "love" -> Color(0xFFFF7AA8)
        "sleeping" -> Color(0xFF9AA9C2)
        else -> null
    }
    val light by animateColorAsState(moodLight ?: Color(0xFFEEF8FF), tween(400), label = "light")
    // The same light as it spills around the screen, on the body and in the aura.
    val glow by animateColorAsState(
        moodLight ?: if (face == "happy") Color(0xFF6FE3A5) else lerp(color, Color.White, 0.42f),
        tween(400), label = "glow",
    )
    val body by animateColorAsState(if (face == "sad") lerp(color, Color.Black, 0.26f) else color, tween(500), label = "body")

    val loop = rememberInfiniteTransition(label = "nilo")
    val lively = face == "working" || face == "alert"
    val breath by loop.animateFloat(
        0f, 1f, infiniteRepeatable(tween(if (lively) 520 else 1700), RepeatMode.Reverse), label = "breath",
    )
    val aura by loop.animateFloat(
        0.55f, if (lively) 1f else 0.75f, infiniteRepeatable(tween(if (face == "alert") 600 else 1500), RepeatMode.Reverse), label = "aura",
    )

    // Blinks, now and then, and twice sometimes.
    val blink = remember { Animatable(1f) }
    LaunchedEffect(Unit) {
        while (true) {
            delay(Random.nextLong(2200, 5200))
            repeat(if (Random.nextInt(5) == 0) 2 else 1) {
                blink.animateTo(0.08f, tween(70))
                blink.animateTo(1f, tween(110))
                delay(90)
            }
        }
    }
    // Looks around.
    val gazeX = remember { Animatable(0f) }
    val gazeY = remember { Animatable(0f) }
    LaunchedEffect(face) {
        while (true) {
            val (x, y) = if (face == "working") Random.nextFloat() * 0.6f - 0.3f to 0.35f
            else Random.nextFloat() * 1.6f - 0.8f to Random.nextFloat() * 1.0f - 0.4f
            launch { gazeX.animateTo(x, tween(380)) }
            gazeY.animateTo(y, tween(380))
            delay(Random.nextLong(1400, 3600))
        }
    }
    // A tap: squash, and a wink.
    val squash = remember { Animatable(0f) }
    val scope = rememberCoroutineScope()

    Canvas(
        modifier.size(size)
            .semantics { contentDescription = "Nilo" }
            .clickable(remember { MutableInteractionSource() }, indication = null) {
                scope.launch {
                    squash.snapTo(0.16f)
                    squash.animateTo(0f, spring(dampingRatio = Spring.DampingRatioMediumBouncy, stiffness = Spring.StiffnessMediumLow))
                }
                scope.launch {
                    expression = if (Random.nextBoolean()) "wink" else "happy"
                    delay(900)
                    expression = null
                }
            }
    ) {
        val s = this.size.minDimension
        // the soft aura in the colour of the glow
        drawCircle(Brush.radialGradient(listOf(glow.copy(alpha = 0.42f * aura), Color.Transparent), center = center, radius = s * 0.62f), radius = s * 0.62f)
        // the shadow
        drawOval(Color.Black.copy(alpha = 0.28f), Offset(s * 0.19f, s * 0.955f), Size(s * 0.62f, s * 0.05f))

        val sq = squash.value + breath * (if (lively) 0.035f else 0.02f)
        // squash and stretch from the feet
        scale(fit * (1f + sq * 0.6f), fit * (1f - sq), pivot = Offset(s / 2, s * 0.98f)) {
            translate(top = -breath * s * (if (lively) 0.02f else 0.008f)) {
                bot(s, body, light, glow, face, blink.value, gazeX.value, gazeY.value, head, outfit)
            }
        }
    }
}

/** How much smaller Nilo gets for his clothes to fit his place, down to [least]. */
private fun fit(head: Piece?, outfit: Piece?, least: Float): Float {
    val above = maxOf(head?.above ?: 0f, outfit?.above ?: 0f)
    val beside = maxOf(head?.beside ?: 0f, outfit?.beside ?: 0f)
    return minOf(100 / (100 + above), 100 / (100 + 2 * beside)).coerceAtLeast(least)
}

/** Nilo standing still, dressed: for a wardrobe full of him. */
@Composable
fun NiloStill(size: Dp, wear: Wear, modifier: Modifier = Modifier, color: Color = Color(0xFFD97757)) {
    val head = remember(wear.head) { headPiece(wear.head) }
    val outfit = remember(wear.outfit) { outfitPiece(wear.outfit) }
    val fit = remember(head, outfit) { fit(head, outfit, 0f) }
    Canvas(modifier.size(size)) {
        val s = this.size.minDimension
        scale(fit, fit, pivot = Offset(s / 2, s * 0.98f)) {
            bot(s, color, Color(0xFFEEF8FF), lerp(color, Color.White, 0.42f), "idle", 1f, 0f, 0f, head, outfit)
        }
    }
}

// Drawn on a 100 x 100 square, like the computer's; u is one unit.
private fun DrawScope.bot(s: Float, body: Color, light: Color, glow: Color, face: String, blink: Float, gx: Float, gy: Float, head: Piece?, outfit: Piece?) {
    val u = s / 100f
    val shade = Color(0xFF2A0D06)
    val ink = lerp(light, Color.White, 0.12f)
    // behind him: a pack, a sword, a cape, a scarf
    outfit?.let { clothes(it.back, u) }
    head?.let { clothes(it.back, u) }
    // four stubby legs
    for (x in listOf(20f, 34f, 57f, 71f)) {
        drawRoundRect(lerp(body, shade, 0.18f), Offset(x * u, 80f * u), Size(9f * u, 17f * u), CornerRadius(3.3f * u))
        outfit?.leg?.let { trousers(it, x, u) }
    }
    // little nubs on each side
    for (x in listOf(0f, 86f)) {
        drawRoundRect(lerp(body, shade, 0.08f), Offset(x * u, 50f * u), Size(14f * u, 14f * u), CornerRadius(5f * u))
        outfit?.arm?.let { sleeve(it, x, x > 50f, u) }
    }
    // the body, lit from above
    drawRoundRect(
        Brush.verticalGradient(
            0f to lerp(body, Color.White, 0.17f), 0.55f to body, 1f to lerp(body, shade, 0.22f),
            startY = 3.5f * u, endY = 86f * u,
        ),
        Offset(5.5f * u, 3.5f * u), Size(89f * u, 82.5f * u), CornerRadius(24f * u),
    )
    // the light of the screen on the body, and along its edge
    val middle = Offset(50f * u, 44.75f * u)
    drawCircle(Brush.radialGradient(listOf(glow.copy(alpha = 0.24f), glow.copy(alpha = 0f)), center = middle, radius = 41f * u), radius = 41f * u, center = middle)
    drawRoundRect(
        lerp(glow, Color.White, 0.3f).copy(alpha = 0.34f), Offset(6.65f * u, 4.65f * u), Size(86.7f * u, 80.2f * u),
        CornerRadius(22.85f * u), style = Stroke(1.5f * u),
    )
    // a gloss on the top
    rotate(-9f, Offset(32.5f * u, 11.5f * u)) {
        drawRoundRect(Color.White.copy(alpha = 0.33f), Offset(19.5f * u, 8f * u), Size(26f * u, 7f * u), CornerRadius(3.5f * u))
    }
    // on him, under the screen: a tunic, a belt
    outfit?.let { clothes(it.body, u) }
    head?.let { clothes(it.body, u) }
    // the screen and its rim of light
    drawRoundRect(
        Brush.verticalGradient(listOf(Color(0xFF1C1C26), Color(0xFF09090E)), startY = 22f * u, endY = 70f * u),
        Offset(13f * u, 22f * u), Size(74f * u, 48f * u), CornerRadius(21.5f * u),
    )
    drawRoundRect(
        glow.copy(alpha = 0.72f), Offset(13.75f * u, 22.75f * u), Size(72.5f * u, 46.5f * u),
        CornerRadius(20.75f * u), style = Stroke(1.5f * u),
    )
    // a blush, when happy
    if (face == "happy") {
        for (x in listOf(18f, 73.5f)) {
            drawRoundRect(Color(0xFFFF8FA3).copy(alpha = 0.7f), Offset(x * u, 55.5f * u), Size(8.5f * u, 4.5f * u), CornerRadius(2.25f * u))
        }
    }
    // the eyes
    val ew = 14f * u; val eh = 21.5f * u
    for (i in 0..1) {
        val cx = (if (i == 0) 34.3f else 65.7f) * u + gx * 4.5f * u
        val cy = 44f * u + gy * 3.5f * u
        val eye = Offset(cx, cy)
        drawCircle(Brush.radialGradient(listOf(glow.copy(alpha = 0.4f), glow.copy(alpha = 0f)), center = eye, radius = eh * 0.75f), radius = eh * 0.75f, center = eye)
        val kind = when (face) {
            "happy" -> "arc"
            "wink" -> if (i == 1) "arc" else "open"
            "sleeping" -> "closed"
            "sad" -> "sad"
            else -> "open"
        }
        when (kind) {
            "arc" -> {
                val p = Path().apply {
                    moveTo(cx - ew * 0.75f, cy + eh * 0.27f)
                    quadraticTo(cx, cy - eh * 0.65f, cx + ew * 0.75f, cy + eh * 0.27f)
                }
                drawPath(p, ink, style = Stroke(4.9f * u, cap = StrokeCap.Round))
            }
            "closed" -> {
                val p = Path().apply {
                    moveTo(cx - ew * 0.75f, cy - eh * 0.15f)
                    quadraticTo(cx, cy + eh * 0.3f, cx + ew * 0.75f, cy - eh * 0.15f)
                }
                drawPath(p, ink, style = Stroke(4f * u, cap = StrokeCap.Round))
            }
            // its top slants down on the outside
            "sad" -> scale(1f, blink, eye) {
                val left = cx - ew / 2; val right = cx + ew / 2; val top = cy - eh / 2
                val p = Path().apply {
                    moveTo(left, top + eh * (if (i == 0) 0.52f else 0.24f))
                    lineTo(right, top + eh * (if (i == 0) 0.24f else 0.52f))
                    lineTo(right, top + eh * 0.68f)
                    quadraticTo(right, top + eh * 0.96f, cx, top + eh * 0.96f)
                    quadraticTo(left, top + eh * 0.96f, left, top + eh * 0.68f)
                    close()
                }
                drawPath(p, ink)
                drawPath(p, ink, style = Stroke(2f * u, join = StrokeJoin.Round))
            }
            // a capsule of light, with a glint
            else -> scale(1f, blink, eye) {
                val big = if (face == "alert") 1.17f else 1f
                val w = ew * big
                val h = eh * big * (if (face == "working") 0.78f else 1f)
                drawRoundRect(ink, Offset(cx - w / 2, cy - h / 2), Size(w, h), CornerRadius(w * 0.43f))
                drawCircle(Color.White, w * 0.17f, Offset(cx + w * 0.16f, cy - h * 0.22f))
            }
        }
        // a brow, only when it says something
        if (face == "alert" || face == "sad") {
            val by = cy - eh / 2 - (if (face == "alert") 6.8f else 5f) * u
            rotate((if (i == 0) -1f else 1f) * (if (face == "alert") -8f else 18f), Offset(cx, by)) {
                drawRoundRect(ink.copy(alpha = 0.9f), Offset(cx - 5.5f * u, by - 1.3f * u), Size(11f * u, 2.6f * u), CornerRadius(1.3f * u))
            }
        }
    }
    // the mouth
    when (face) {
        "alert" -> drawCircle(ink, 2.55f * u, Offset(50f * u, 60.2f * u), style = Stroke(2.4f * u))
        "happy", "wink" -> {
            val p = Path().apply {
                moveTo(42.8f * u, 58.2f * u)
                quadraticTo(50f * u, 65.4f * u, 57.2f * u, 58.2f * u)
            }
            drawPath(p, ink, style = Stroke(3.2f * u, cap = StrokeCap.Round))
        }
        "sad" -> {
            val p = Path().apply {
                moveTo(46f * u, 62.6f * u)
                quadraticTo(50f * u, 56.6f * u, 54f * u, 62.6f * u)
            }
            drawPath(p, ink, style = Stroke(3.2f * u, cap = StrokeCap.Round))
        }
        else -> {
            val w = (if (face == "working" || face == "sleeping") 6f else 9f) * u
            val h = maxOf(1.2f, 2.8f * u)
            drawRoundRect(ink.copy(alpha = 0.85f), Offset(50f * u - w / 2, 60.2f * u - h / 2), Size(w, h), CornerRadius(h / 2))
        }
    }
    // over everything: a hat, a fringe
    outfit?.let { clothes(it.front, u) }
    head?.let { clothes(it.front, u) }
}

/** Nilo as a picture, for what can't draw it: a tile, a widget. */
fun niloPicture(px: Int, mood: String, wear: Wear, color: Color = Color(0xFFD97757)): ImageBitmap {
    val picture = ImageBitmap(px, px)
    val head = headPiece(wear.head)
    val outfit = outfitPiece(wear.outfit)
    val light = when (mood) {
        "working" -> Color(0xFF8FE3FF)
        "alert", "waiting" -> Color(0xFFFFC85C)
        else -> Color(0xFFEEF8FF)
    }
    val s = px.toFloat()
    CanvasDrawScope().draw(Density(1f), LayoutDirection.Ltr, androidx.compose.ui.graphics.Canvas(picture), Size(s, s)) {
        val fit = fit(head, outfit, 0f)
        scale(fit, fit, pivot = Offset(s / 2, s * 0.98f)) {
            bot(s, color, light, lerp(color, Color.White, 0.42f), if (mood == "waiting") "alert" else mood, 1f, 0f, 0f, head, outfit)
        }
    }
    return picture
}
