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
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material3.FilterChip
import androidx.compose.material3.FilterChipDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.OutlinedButton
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
import androidx.compose.ui.graphics.compositeOver
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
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
fun Tag(text: String, color: Color, ground: Color = Palette.card) {
    val tint = color.copy(alpha = 0.15f)
    Text(
        text, color = color.on(tint.compositeOver(ground)), fontSize = 11.sp, fontWeight = FontWeight.SemiBold,
        modifier = Modifier.clip(Palette.skin.chipShape).background(tint).padding(horizontal = 8.dp, vertical = 2.dp),
    )
}

/** One plan-usage window as a ring: how much is used, and its name under it. */
@Composable
fun UsageRing(label: String, percent: Double, resetsAt: Long, now: Long, ink: HeroInk) {
    val tone = when {
        percent >= 90 -> Palette.bad
        percent >= 70 -> Palette.warn
        else -> Palette.good
    }.on(ink.ground)
    Row(verticalAlignment = Alignment.CenterVertically) {
        Box(contentAlignment = Alignment.Center) {
            Canvas(Modifier.size(40.dp)) {
                val stroke = 4.dp.toPx()
                val inset = stroke / 2
                val arcSize = Size(size.width - stroke, size.height - stroke)
                drawArc(ink.line, 0f, 360f, false, Offset(inset, inset), arcSize, style = Stroke(stroke))
                drawArc(
                    tone, -90f, (360 * percent.coerceIn(0.0, 100.0) / 100).toFloat(), false,
                    Offset(inset, inset), arcSize, style = Stroke(stroke, cap = StrokeCap.Round),
                )
            }
            Text("${percent.toInt()}", fontSize = 12.sp, fontWeight = FontWeight.Bold, color = ink.text)
        }
        Spacer(Modifier.width(8.dp))
        Column {
            Text(label, fontSize = 13.sp, fontWeight = FontWeight.SemiBold, color = ink.text)
            if (resetsAt > 0) Text(ago(resetsAt * 1000, now), fontSize = 11.sp, color = ink.dim)
        }
    }
}

/** "3 min ago", "in 2 hours", against the computer's clock. */
fun ago(time: Long, now: Long): String =
    DateUtils.getRelativeTimeSpanString(time, if (now > 0) now else System.currentTimeMillis(), DateUtils.MINUTE_IN_MILLIS).toString()

/** The top of a page: back, and its name. */
@Composable
fun Title(text: String, onBack: (() -> Unit)?, more: @Composable () -> Unit = {}) = LookHeader { ink, _ ->
    if (onBack != null) IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, stringResource(R.string.back), tint = ink) }
    Text(
        text, fontSize = 22.sp, fontWeight = FontWeight.Bold, fontFamily = Palette.head, color = ink,
        modifier = Modifier.weight(1f).semantics { heading() },
    )
    more()
}

/** One of a few, side by side. */
@Composable
fun Choices(labels: List<String>, selected: Int, onSelect: (Int) -> Unit) {
    Row(Modifier.horizontalScroll(rememberScrollState()).selectableGroup(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        labels.forEachIndexed { i, label ->
            FilterChip(
                selected = i == selected, onClick = { onSelect(i) }, label = { Text(label) },
                shape = Palette.skin.chipShape, colors = FilterChipDefaults.filterChipColors(
                    selectedContainerColor = Palette.accent.copy(alpha = 0.2f), selectedLabelColor = Palette.text, labelColor = Palette.dim,
                ),
            )
        }
    }
}

/** Small actions that wrap when they don't fit. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
fun Pills(actions: List<Pair<String, () -> Unit>>) {
    FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
        for ((label, act) in actions) OutlinedButton(shape = Palette.button, onClick = act) { Text(label, color = Palette.text) }
    }
}

/** A share of something as a bar: tasks done, a full memory. */
@Composable
fun Gauge(share: Float, color: Color, modifier: Modifier = Modifier) {
    Box(modifier.fillMaxWidth().height(6.dp).clip(CircleShape).background(Palette.line)) {
        Box(Modifier.fillMaxWidth(share.coerceIn(0f, 1f)).height(6.dp).clip(CircleShape).background(color))
    }
}
