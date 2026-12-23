package io.github.mobenlamine.lumo.companion.ui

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
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.drawscope.scale
import androidx.compose.ui.graphics.drawscope.translate
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.Dp
import androidx.compose.foundation.layout.size
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlin.random.Random

/**
 * Lumo as the computer draws him: a blocky terracotta body with little arms and
 * four stubby legs, a soft aura, and a dark screen for a face where the eyes and
 * mouth are drawn in light. The mood changes that light: cyan while working,
 * amber when he needs you, arcs when happy, low slits when sad. He breathes,
 * blinks, looks around, and a tap makes him squash and wink.
 */
@Composable
fun LumoBot(mood: String, size: Dp, modifier: Modifier = Modifier, color: Color = Color(0xFFD97757)) {
    var expression by remember { mutableStateOf<String?>(null) }
    val face = expression ?: when (mood) {
        "waiting" -> "alert"
        else -> mood
    }
    val light by animateColorAsState(
        when (face) {
            "working" -> Color(0xFF8FE3FF)
            "thinking" -> Color(0xFFC4B8FF)
            "alert" -> Color(0xFFFFC85C)
            "sad" -> Color(0xFF8FB0FF)
            "love" -> Color(0xFFFF7AA8)
            else -> Color(0xFFEEF8FF)
        },
        tween(400), label = "light",
    )
    val body by animateColorAsState(if (face == "sad") lerp(color, Color.Black, 0.26f) else color, tween(500), label = "body")

    val loop = rememberInfiniteTransition(label = "lumo")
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
            .semantics { contentDescription = "Lumo" }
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
        // the soft aura in the colour of the light
        drawCircle(Brush.radialGradient(listOf(light.copy(alpha = 0.42f * aura), Color.Transparent), center = center, radius = s * 0.62f), radius = s * 0.62f)
        // the shadow
        drawOval(Color.Black.copy(alpha = 0.28f), Offset(s * 0.19f, s * 0.955f), Size(s * 0.62f, s * 0.05f))

        val sq = squash.value + breath * (if (lively) 0.035f else 0.02f)
        // squash and stretch from the feet
        scale(1f + sq * 0.6f, 1f - sq, pivot = Offset(s / 2, s * 0.98f)) {
            translate(top = -breath * s * (if (lively) 0.02f else 0.008f)) {
                bot(s, body, light, face, blink.value, gazeX.value, gazeY.value)
            }
        }
    }
}

private fun DrawScope.bot(s: Float, body: Color, light: Color, face: String, blink: Float, gx: Float, gy: Float) {
    val dark1 = lerp(body, Color.Black, 0.08f)
    val dark2 = lerp(body, Color.Black, 0.16f)
    // four stubby legs
    for (x in listOf(0.24f, 0.36f, 0.55f, 0.67f)) {
        drawRoundRect(dark2, Offset(x * s, 0.8f * s), Size(0.09f * s, 0.17f * s), CornerRadius(0.03f * s))
    }
    // little arms on each side
    for (x in listOf(0.0f, 0.86f)) {
        drawRoundRect(dark1, Offset(x * s, 0.5f * s), Size(0.14f * s, 0.14f * s), CornerRadius(0.045f * s))
    }
    // the body, lit from above
    val bx = 0.06f * s; val by = 0.04f * s; val bw = 0.88f * s; val bh = 0.82f * s
    drawRoundRect(
        Brush.verticalGradient(listOf(lerp(body, Color.White, 0.14f), body, lerp(body, Color.Black, 0.18f)), startY = by, endY = by + bh),
        Offset(bx, by), Size(bw, bh), CornerRadius(bw * 0.26f),
    )
    drawRoundRect(Color.White.copy(alpha = 0.22f), Offset(bx, by), Size(bw, bh), CornerRadius(bw * 0.26f), style = Stroke(s * 0.018f))
    // a shine on the top
    drawRoundRect(Color.White.copy(alpha = 0.32f), Offset(0.16f * s, 0.05f * s), Size(0.28f * s, 0.085f * s), CornerRadius(0.0425f * s))
    // the screen
    val sx = 0.15f * s; val sy = 0.26f * s; val sw = 0.70f * s; val sh = 0.42f * s
    drawRoundRect(
        Brush.verticalGradient(listOf(if (face == "sad") Color(0xFF1A1D2B) else Color(0xFF1D1D27), Color(0xFF0B0B10)), startY = sy, endY = sy + sh),
        Offset(sx, sy), Size(sw, sh), CornerRadius(sh * 0.46f),
    )
    // the eyes
    val ew = 0.115f * s; val eh = 0.19f * s
    for (i in 0..1) {
        val cx = (if (i == 0) 0.355f else 0.645f) * s + gx * s * 0.045f
        val cy = 0.455f * s + gy * s * 0.035f
        val kind = when (face) {
            "happy" -> "arc"
            "wink" -> if (i == 1) "arc" else "open"
            "sleeping" -> "closed"
            else -> "open"
        }
        when (kind) {
            "arc" -> {
                val p = Path().apply {
                    moveTo(cx - ew * 0.75f, cy + eh * 0.12f)
                    quadraticTo(cx, cy - eh * 0.8f, cx + ew * 0.75f, cy + eh * 0.12f)
                }
                drawPath(p, light, style = Stroke(s * 0.04f, cap = StrokeCap.Round))
            }
            "closed" -> {
                val p = Path().apply {
                    moveTo(cx - ew * 0.75f, cy)
                    quadraticTo(cx, cy + eh * 0.45f, cx + ew * 0.75f, cy)
                }
                drawPath(p, light, style = Stroke(s * 0.035f, cap = StrokeCap.Round))
            }
            else -> {
                val w = if (face == "sad") ew * 1.3f else ew
                val h = (when (face) {
                    "sad" -> eh * 0.42f
                    "working" -> eh * 0.78f
                    else -> eh
                }) * blink
                drawOval(light.copy(alpha = 0.16f), Offset(cx - ew * 1.05f, cy - eh * 0.75f), Size(ew * 2.1f, eh * 1.5f))
                rotate(if (face == "sad") (if (i == 0) -16f else 16f) else 0f, Offset(cx, cy)) {
                    drawRoundRect(light, Offset(cx - w / 2, cy - h / 2), Size(w, h), CornerRadius(minOf(w, h) * (if (face == "sad") 0.5f else 0.34f)))
                }
            }
        }
    }
    // the mouth
    val my = 0.6f * s
    when (face) {
        "alert" -> drawCircle(light, s * 0.0375f, Offset(s / 2, my), style = Stroke(s * 0.024f))
        "happy", "wink" -> {
            val p = Path().apply {
                moveTo(s * 0.46f, my - s * 0.01f)
                quadraticTo(s * 0.5f, my + s * 0.035f, s * 0.54f, my - s * 0.01f)
            }
            drawPath(p, light, style = Stroke(s * 0.024f, cap = StrokeCap.Round))
        }
        "sad" -> {
            val p = Path().apply {
                moveTo(s * 0.46f, my + s * 0.015f)
                quadraticTo(s * 0.5f, my - s * 0.02f, s * 0.54f, my + s * 0.015f)
            }
            drawPath(p, light, style = Stroke(s * 0.022f, cap = StrokeCap.Round))
        }
        else -> {
            val w = if (face == "working") s * 0.06f else s * 0.09f
            val h = maxOf(1.2f, s * 0.028f)
            drawRoundRect(light.copy(alpha = 0.85f), Offset(s / 2 - w / 2, my - h / 2), Size(w, h), CornerRadius(h / 2))
        }
    }
}
