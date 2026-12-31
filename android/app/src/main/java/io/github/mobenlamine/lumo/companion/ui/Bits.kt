package io.github.mobenlamine.lumo.companion.ui

import android.text.format.DateUtils
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.scale
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.mobenlamine.lumo.companion.R

/** Lumo himself, drawn live like on the computer. See [LumoBot]. */
@Composable
fun Mascot(mood: String, size: Dp, modifier: Modifier = Modifier) = LumoBot(mood, size, modifier)

/** A colored dot. */
@Composable
fun Dot(color: Color, size: Dp = 8.dp) {
    Box(Modifier.size(size).clip(CircleShape).background(color))
}

/** A soft pill with a word in it. */
@Composable
fun Tag(text: String, color: Color) {
    Text(
        text, color = color, fontSize = 11.sp, fontWeight = FontWeight.SemiBold,
        modifier = Modifier.clip(RoundedCornerShape(50)).background(color.copy(alpha = 0.15f)).padding(horizontal = 8.dp, vertical = 2.dp),
    )
}

/** One plan-usage window as a ring: how much is used, and its name under it. */
@Composable
fun UsageRing(label: String, percent: Double, resetsAt: Long, now: Long, onDark: Boolean = false) {
    val textColor = if (onDark) Color(0xFFF3F3F7) else Palette.text
    val dimColor = if (onDark) Color(0xFF9C9CAA) else Palette.dim
    val track = if (onDark) Color(0xFF2C2C36) else Palette.line
    val tone = when {
        percent >= 90 -> Palette.bad
        percent >= 70 -> Palette.warn
        else -> Palette.good
    }
    Row(verticalAlignment = Alignment.CenterVertically) {
        Box(contentAlignment = Alignment.Center) {
            Canvas(Modifier.size(40.dp)) {
                val stroke = 4.dp.toPx()
                val inset = stroke / 2
                val arcSize = Size(size.width - stroke, size.height - stroke)
                drawArc(track, 0f, 360f, false, Offset(inset, inset), arcSize, style = Stroke(stroke))
                drawArc(
                    tone, -90f, (360 * percent.coerceIn(0.0, 100.0) / 100).toFloat(), false,
                    Offset(inset, inset), arcSize, style = Stroke(stroke, cap = StrokeCap.Round),
                )
            }
            Text("${percent.toInt()}", fontSize = 12.sp, fontWeight = FontWeight.Bold, color = textColor)
        }
        Spacer(Modifier.width(8.dp))
        Column {
            Text(label, fontSize = 13.sp, fontWeight = FontWeight.SemiBold, color = textColor)
            if (resetsAt > 0) Text(ago(resetsAt * 1000, now), fontSize = 11.sp, color = dimColor)
        }
    }
}

/** "3 min ago", "in 2 hours", against the computer's clock. */
fun ago(time: Long, now: Long): String =
    DateUtils.getRelativeTimeSpanString(time, if (now > 0) now else System.currentTimeMillis(), DateUtils.MINUTE_IN_MILLIS).toString()
