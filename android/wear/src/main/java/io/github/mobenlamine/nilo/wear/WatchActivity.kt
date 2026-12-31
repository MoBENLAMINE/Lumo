package io.github.mobenlamine.nilo.wear

import androidx.compose.ui.text.style.TextDirection
import androidx.compose.ui.text.TextStyle
import android.app.RemoteInput
import android.content.Context
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.painter.ColorPainter
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.res.pluralStringResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.wear.compose.foundation.lazy.ScalingLazyColumn
import androidx.wear.compose.foundation.lazy.ScalingLazyListScope
import androidx.wear.compose.foundation.lazy.ScalingLazyListState
import androidx.wear.compose.foundation.lazy.items
import androidx.wear.compose.foundation.lazy.rememberScalingLazyListState
import androidx.wear.compose.material.Button
import androidx.wear.compose.material.ButtonDefaults
import androidx.wear.compose.material.Chip
import androidx.wear.compose.material.ChipDefaults
import androidx.wear.compose.material.Colors
import androidx.wear.compose.material.MaterialTheme
import androidx.wear.compose.material.PositionIndicator
import androidx.wear.compose.material.Scaffold
import androidx.wear.compose.material.Shapes
import androidx.wear.compose.material.Text
import androidx.wear.compose.material.TimeText
import androidx.wear.compose.material.TitleCard
import androidx.wear.input.RemoteInputIntentHelper
import com.google.android.gms.wearable.DataClient
import com.google.android.gms.wearable.DataEvent
import com.google.android.gms.wearable.DataEventBuffer
import com.google.android.gms.wearable.DataMapItem
import com.google.android.gms.wearable.Wearable
import io.github.mobenlamine.nilo.companion.LookSide
import io.github.mobenlamine.nilo.companion.Looks
import io.github.mobenlamine.nilo.companion.Tint
import io.github.mobenlamine.nilo.companion.ui.LocalWear
import io.github.mobenlamine.nilo.companion.ui.NiloBot
import io.github.mobenlamine.nilo.companion.ui.Wear
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.launch
import org.json.JSONObject

/** The phone's theme, always in its dark version. */
internal val LocalLook = staticCompositionLocalOf { Looks.classic.dark.onScreen() }
internal val Good @Composable get() = Color(LocalLook.current.good)
internal val Bad @Composable get() = Color(LocalLook.current.bad)
internal val Warn @Composable get() = Color(LocalLook.current.warn)
internal val Dim @Composable get() = Color(LocalLook.current.dim)
internal val Ink @Composable get() = Color(LocalLook.current.text)

/** This colour, made to read on a card of that status. */
@Composable
internal fun Color.on(status: String): Color {
    val look = LocalLook.current
    return Color(Tint.readable(toArgb().toLong() and 0xFFFFFFFF, listOf(look.tone(status))))
}

/** What sits on a coloured button. */
@Composable
internal fun over(color: Color) = Color(Tint.on(color.toArgb().toLong() and 0xFFFFFFFF))

@Composable
internal fun WatchTheme(look: LookSide, content: @Composable () -> Unit) = CompositionLocalProvider(LocalLook provides look) {
    MaterialTheme(
        colors = Colors(
            primary = Color(look.accent), onPrimary = Color(Tint.on(look.accent)), background = Color(look.bg), onBackground = Color(look.text),
            surface = Color(look.control), onSurface = Color(Tint.readable(look.text, listOf(look.control))),
            onSurfaceVariant = Color(look.dim), error = Color(look.bad),
        ),
        shapes = Shapes(large = RoundedCornerShape(look.radius.dp)),
        content = content,
    )
}

/** A card in the theme's colour for this status, when it tints its cards. */
@Composable
internal fun cardPaint(status: String) = ColorPainter(Color(LocalLook.current.tone(status)))

class WatchActivity : ComponentActivity(), DataClient.OnDataChangedListener {
    private var state by mutableStateOf<WatchState?>(null)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        state = WatchState.cached(this)
        setContent {
            WatchTheme(state?.look ?: Looks.classic.dark.onScreen()) {
                CompositionLocalProvider(LocalWear provides (state?.wear ?: Wear())) { WatchPages(state, ::finish) }
            }
        }
    }

    override fun onResume() {
        super.onResume()
        Wearable.getDataClient(this).addListener(this)
        lifecycleScope.launch {
            WatchState.fetch(this@WatchActivity)?.let { json ->
                WatchState.cache(this@WatchActivity, json)
                state = WatchState.parse(json)
            }
        }
    }

    override fun onPause() {
        Wearable.getDataClient(this).removeListener(this)
        super.onPause()
    }

    override fun onDataChanged(events: DataEventBuffer) {
        for (e in events) {
            if (e.type != DataEvent.TYPE_CHANGED || e.dataItem.uri.path != WatchState.STATE_PATH) continue
            val json = DataMapItem.fromDataItem(e.dataItem).dataMap.getString("json") ?: continue
            WatchState.cache(this, json)
            state = WatchState.parse(json)
        }
    }
}

/** A page of the watch: a list that turns with the crown. */
@Composable
internal fun WatchList(list: ScalingLazyListState = rememberScalingLazyListState(), content: ScalingLazyListScope.() -> Unit) =
    Scaffold(modifier = Modifier.background(MaterialTheme.colors.background), timeText = { TimeText() }, positionIndicator = { PositionIndicator(list) }) {
        ScalingLazyColumn(Modifier.fillMaxWidth(), state = list, verticalArrangement = Arrangement.spacedBy(6.dp), content = content)
    }

/** The first page: what waits on you, what every session is doing, then the ways to the rest. */
@Composable
internal fun HomePage(state: WatchState?, list: ScalingLazyListState, answered: MutableList<String>, open: (String) -> Unit) {
    val requests = state?.requests.orEmpty().filter { it.computer + it.id !in answered }
    val noted = rememberNote(state?.computer.orEmpty())
    val now = rememberNow(state?.timers?.next(System.currentTimeMillis()) != null)
    val noteLabel = stringResource(R.string.note)
    WatchList(list) {
        item { NiloBot(if (requests.isNotEmpty()) "alert" else state?.mood ?: "sleeping", 64.dp) }
        item {
            val text = when {
                state == null -> stringResource(R.string.open_phone)
                !state.paired -> stringResource(R.string.not_paired)
                !state.online -> stringResource(R.string.offline)
                requests.isNotEmpty() -> pluralStringResource(R.plurals.waiting, requests.size, requests.size)
                state.headline.isNotBlank() -> state.headline
                state.working > 0 -> pluralStringResource(R.plurals.working, state.working, state.working)
                else -> stringResource(R.string.all_quiet)
            }
            Text(
                text, textAlign = TextAlign.Center, fontSize = 14.sp, maxLines = 3, overflow = TextOverflow.Ellipsis,
                color = if (requests.isNotEmpty()) Warn else Ink, modifier = Modifier.padding(horizontal = 12.dp),
            )
        }
        items(requests, key = { it.computer + it.id }) { r -> RequestCard(r) { answered += r.computer + r.id } }
        items(state?.sessions.orEmpty(), key = { "s" + it.computer + it.id }) { s -> SessionCard(s) { open(sessionPage(s)) } }
        if (state?.worn != null && state.online) {
            item { Way(stringResource(R.string.timers), state.timers.next(now)?.let(WatchTimers::clock)) { open(TIMERS) } }
            item { Way(stringResource(R.string.remote), stringResource(R.string.remote_about)) { open(REMOTE) } }
            item { Way(stringResource(R.string.wardrobe), pieceName(state.worn.head)) { open(WARDROBE) } }
            item { Way(stringResource(R.string.new_session), null) { open(NEW) } }
            item { Way(stringResource(R.string.chat), null) { open(CHAT) } }
            item { Way(noteLabel, noted.said?.let { stringResource(it) }) { noted.ask(noteLabel) } }
        }
        if (state != null && state.fiveHour >= 0) item {
            Column(Modifier.fillMaxWidth().padding(horizontal = 14.dp, vertical = 6.dp), verticalArrangement = Arrangement.spacedBy(5.dp)) {
                Plan(stringResource(R.string.five_hours), state.fiveHour)
                if (state.sevenDay >= 0) Plan(stringResource(R.string.seven_days), state.sevenDay)
            }
        }
    }
}

/** A session: how far along it is, and its last words. */
@Composable
private fun SessionCard(s: WatchSession, onOpen: () -> Unit) = TitleCard(
    onClick = onOpen, backgroundPainter = cardPaint(s.status),
    title = { Text(s.name.ifEmpty { s.project }, maxLines = 1, overflow = TextOverflow.Ellipsis, fontSize = 13.sp, color = Ink) },
) {
    Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
        val going = s.status == "working" || s.status == "waiting"
        Text(
            if (going) s.activity.ifEmpty { s.text } else s.text, fontSize = 12.sp,
            color = if (s.failed) Bad.on(s.status) else Dim, maxLines = 3, overflow = TextOverflow.Ellipsis,
        )
        if (s.tasks.isNotEmpty()) Progress(s.done, s.tasks.size)
    }
}

private const val KEY_SAID = "said"

/** Opens the watch's own input (voice first, then keyboard); [onSaid] gets what you said. */
@Composable
internal fun rememberVoice(onSaid: (String) -> Unit): (String) -> Unit {
    val said by rememberUpdatedState(onSaid)
    val launcher = rememberLauncherForActivityResult(ActivityResultContracts.StartActivityForResult()) { result ->
        val text = result.data?.let { RemoteInput.getResultsFromIntent(it) }?.getCharSequence(KEY_SAID)?.toString()?.trim()
        if (!text.isNullOrEmpty()) said(text)
    }
    return { label ->
        val intent = RemoteInputIntentHelper.createActionRemoteInputIntent()
        RemoteInputIntentHelper.putRemoteInputsExtra(intent, listOf(RemoteInput.Builder(KEY_SAID).setLabel(label).build()))
        runCatching { launcher.launch(intent) }
    }
}

@Composable
private fun RequestCard(r: WatchRequest, onAnswered: () -> Unit) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val haptics = LocalHapticFeedback.current
    var busy by remember { mutableStateOf(false) }

    fun send(action: String, extra: JSONObject.() -> Unit = {}) {
        if (busy) return
        busy = true
        haptics.performHapticFeedback(HapticFeedbackType.LongPress)
        scope.launch {
            val body = JSONObject().put("computer", r.computer).put("request", r.id).put("action", action).apply(extra)
            if (Phone.tell(context, body)) onAnswered()
            busy = false
        }
    }

    // Say why, or what to do instead: Claude reads it with the refusal.
    val sayLabel = stringResource(if (r.kind == "plan") R.string.say_change else R.string.say_why)
    val ask = rememberVoice { text -> send(if (r.kind == "plan") "keepPlanning" else "deny") { put("text", text) } }

    TitleCard(
        onClick = {}, backgroundPainter = cardPaint("waiting"),
        title = {
            Text(
                listOf(r.project, r.computerName).filter { it.isNotBlank() }.joinToString(" · "),
                maxLines = 1, overflow = TextOverflow.Ellipsis, fontSize = 12.sp, color = Ink,
            )
        },
    ) {
        Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
            Text(r.title, fontWeight = FontWeight.Bold, color = if (r.risky) Bad.on("waiting") else Ink, fontSize = 14.sp)
            if (r.question != null) Text(r.question.text, fontSize = 13.sp, color = Ink)
            else if (r.detail.isNotBlank()) Text("\u2066${r.detail}\u2069", fontSize = 12.sp, color = Dim, maxLines = 4, overflow = TextOverflow.Ellipsis, style = TextStyle(textDirection = TextDirection.Ltr))
            Spacer(Modifier.height(4.dp))
            when {
                r.question != null -> for (o in r.question.options) Chip(
                    onClick = { send("answer") { put("question", r.question.text); put("label", o) } },
                    label = { Text(o, maxLines = 2) }, enabled = !busy,
                    colors = ChipDefaults.secondaryChipColors(), modifier = Modifier.fillMaxWidth(),
                )
                r.kind == "permission" || r.kind == "plan" -> Row(
                    Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceEvenly, verticalAlignment = Alignment.CenterVertically,
                ) {
                    Button(
                        onClick = { send(if (r.kind == "plan") "keepPlanning" else "deny") }, enabled = !busy,
                        colors = ButtonDefaults.buttonColors(backgroundColor = Bad), modifier = Modifier.size(ButtonDefaults.SmallButtonSize),
                    ) { Text("✕", fontSize = 18.sp, color = over(Bad)) }
                    if (r.guarded) Text(stringResource(R.string.allow_on_phone), fontSize = 11.sp, color = Dim, textAlign = TextAlign.Center, modifier = Modifier.padding(horizontal = 4.dp))
                    else Button(
                        onClick = { send("allow") }, enabled = !busy,
                        colors = ButtonDefaults.buttonColors(backgroundColor = Good), modifier = Modifier.size(ButtonDefaults.SmallButtonSize),
                    ) { Text("✓", fontSize = 18.sp, color = over(Good)) }
                }
                else -> Text(stringResource(R.string.answer_on_phone), fontSize = 11.sp, color = Dim)
            }
            if (r.canAlways && !r.guarded && r.kind == "permission") Chip(
                onClick = { send("always") }, label = { Text(stringResource(R.string.always), maxLines = 2) }, enabled = !busy,
                colors = ChipDefaults.secondaryChipColors(), modifier = Modifier.fillMaxWidth(),
            )
            if (r.question == null && (r.kind == "permission" || r.kind == "plan")) Chip(
                onClick = { ask(sayLabel) }, label = { Text(sayLabel, maxLines = 2) }, enabled = !busy,
                colors = ChipDefaults.secondaryChipColors(), modifier = Modifier.fillMaxWidth(),
            )
        }
    }
}
