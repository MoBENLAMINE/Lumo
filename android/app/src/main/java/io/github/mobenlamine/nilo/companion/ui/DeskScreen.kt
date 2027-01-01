package io.github.mobenlamine.nilo.companion.ui

import android.graphics.BitmapFactory
import android.util.Base64
import android.widget.Toast
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.IntrinsicSize
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.compose.LocalLifecycleOwner
import androidx.lifecycle.repeatOnLifecycle
import io.github.mobenlamine.nilo.companion.Desk
import io.github.mobenlamine.nilo.companion.Nilo
import io.github.mobenlamine.nilo.companion.NiloState
import io.github.mobenlamine.nilo.companion.NowPlaying
import io.github.mobenlamine.nilo.companion.R
import io.github.mobenlamine.nilo.companion.Recap
import io.github.mobenlamine.nilo.companion.Timers
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import org.json.JSONObject

/** Asks the computer for something and says so when it doesn't answer. */
@Composable
private fun rememberAsk(computerId: String, then: suspend () -> Unit = {}): (String, JSONObject.() -> Unit) -> Unit {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val failed = stringResource(R.string.desk_failed)
    val after by rememberUpdatedState(then)
    return { what, body ->
        scope.launch {
            if (Nilo.ask(computerId, what, JSONObject().apply(body)) == null) Toast.makeText(context, failed, Toast.LENGTH_LONG).show()
            after()
        }
    }
}

/** Runs [block] again and again, while the page is on the screen: nothing is asked of the computer otherwise. */
@Composable
internal fun WhileShown(key: Any?, everyMs: () -> Long, block: suspend () -> Unit) {
    val owner = LocalLifecycleOwner.current
    val run by rememberUpdatedState(block)
    val every by rememberUpdatedState(everyMs)
    LaunchedEffect(key, owner) {
        owner.repeatOnLifecycle(Lifecycle.State.STARTED) {
            while (true) {
                run()
                delay(every())
            }
        }
    }
}

/** The computer in your hand: Nilo's clothes, new sessions, the music, the sound, the timers, your notes. */
@Composable
fun DeskScreen(computerId: String, name: String, state: NiloState?, onWardrobe: () -> Unit, onSessions: () -> Unit, onChat: () -> Unit) {
    var desk by remember(computerId) { mutableStateOf<Desk?>(null) }
    var cover by remember(computerId) { mutableStateOf<Pair<String, ImageBitmap?>?>(null) }
    suspend fun look() {
        val d = Nilo.ask(computerId, "desk")?.let(Desk::parse)
        if (d != null) desk = d
        val key = d?.music?.cover.orEmpty()
        if (key.isNotEmpty() && cover?.first != key) cover = key to Nilo.ask(computerId, "cover")?.optString("data")?.let(::picture)
    }
    val known = state?.wear != null
    if (known) WhileShown(computerId, { 2_000 }) { look() }
    val ask = rememberAsk(computerId) { delay(150); look() }
    DeskPage(name, state, desk, cover?.takeIf { it.first == desk?.music?.cover }?.second, ask, onWardrobe, onSessions, onChat) { days ->
        Nilo.ask(computerId, "recap", JSONObject().put("days", days))?.let(Recap::parse)
    }
}

private fun picture(base64: String): ImageBitmap? = runCatching {
    val bytes = Base64.decode(base64, Base64.DEFAULT)
    BitmapFactory.decodeByteArray(bytes, 0, bytes.size)?.asImageBitmap()
}.getOrNull()

@Composable
internal fun DeskPage(
    name: String, state: NiloState?, desk: Desk?, cover: ImageBitmap?, ask: (String, JSONObject.() -> Unit) -> Unit,
    onWardrobe: () -> Unit, onSessions: () -> Unit, onChat: () -> Unit, recap: suspend (Int) -> Recap?,
) {
    LazyColumn(Modifier.fillMaxSize(), contentPadding = PaddingValues(16.dp), verticalArrangement = Arrangement.spacedBy(Palette.skin.gap)) {
        item(key = "title") { Title(name, null) }
        val worn = state?.wear
        if (worn == null) {
            item(key = "old") {
                Text(
                    stringResource(if (state == null) R.string.offline_help else R.string.desk_old), color = Palette.text, fontSize = 14.sp, lineHeight = 20.sp,
                    modifier = Modifier.fillMaxWidth().clip(Palette.skin.cardShape).background(Palette.warn.copy(alpha = 0.12f)).padding(14.dp),
                )
            }
            return@LazyColumn
        }
        item(key = "wear") {
            LookCard(Modifier.fillMaxWidth().clickable(role = Role.Button, onClick = onWardrobe)) {
                Row(Modifier.padding(14.dp), verticalAlignment = Alignment.CenterVertically) {
                    NiloBot(state.mood, 84.dp, wear = Wear(worn.worn, worn.outfit))
                    Spacer(Modifier.width(14.dp))
                    Column(Modifier.weight(1f)) {
                        Text(stringResource(R.string.wardrobe), color = Palette.text, fontSize = 17.sp, fontWeight = FontWeight.SemiBold, fontFamily = Palette.head)
                        Text(
                            listOf(pieceName(worn.head, false), pieceName(worn.outfit, true)).distinct().joinToString(" · "),
                            color = Palette.dim, fontSize = 13.sp,
                        )
                        Text(stringResource(R.string.wardrobe_open), color = Palette.accent, fontSize = 13.sp, modifier = Modifier.padding(top = 4.dp))
                    }
                }
            }
        }
        item(key = "claude") {
            Row(Modifier.height(IntrinsicSize.Min), horizontalArrangement = Arrangement.spacedBy(Palette.skin.gap)) {
                Door(stringResource(R.string.sessions_door), stringResource(R.string.sessions_door_about), Modifier.weight(1f).fillMaxHeight(), onSessions)
                Door(stringResource(R.string.chat), stringResource(R.string.chat_about), Modifier.weight(1f).fillMaxHeight(), onChat)
            }
        }
        if (desk != null) {
            if (desk.music.available) item(key = "music") { MusicCard(desk.music, cover, ask) }
            item(key = "sound") { SoundCard(desk, ask) }
        }
        item(key = "timers") { TimersCard(state.timers, state.skew, ask) }
        if (desk != null) {
            item(key = "machine") { MachineCard(desk, ask) }
            item(key = "notes") { NotesCard(desk, state, ask) }
            if (desk.shelf.isNotEmpty()) item(key = "shelf") { ShelfCard(desk, ask) }
        }
        item(key = "recap") { RecapCard(recap) }
    }
}

@Composable
private fun Door(title: String, about: String, modifier: Modifier, onClick: () -> Unit) {
    LookCard(modifier.clickable(role = Role.Button, onClick = onClick)) {
        Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
            Text(title, color = Palette.text, fontSize = 16.sp, fontWeight = FontWeight.SemiBold, fontFamily = Palette.head)
            Text(about, color = Palette.dim, fontSize = 13.sp, lineHeight = 17.sp, minLines = 2)
        }
    }
}

@Composable
private fun CardTitle(text: String, end: @Composable () -> Unit = {}) = Row(verticalAlignment = Alignment.CenterVertically) {
    Text(text, color = Palette.dim, fontSize = 13.sp, fontWeight = FontWeight.SemiBold, modifier = Modifier.weight(1f))
    end()
}

@Composable
private fun Stack(content: @Composable () -> Unit) = LookCard(Modifier.fillMaxWidth()) {
    Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) { content() }
}

// ---------------------------------------------------------------- music and sound

private enum class Key { Previous, Play, Pause, Next }

@Composable
private fun MediaKey(key: Key, label: String, big: Boolean = false, onClick: () -> Unit) {
    val ground = if (big) Palette.skin.fill else Color.Transparent
    val ink = if (big) Palette.skin.onFill else Palette.text
    Box(
        Modifier.size(if (big) 56.dp else 48.dp).clip(Palette.button).background(ground)
            .clickable(role = Role.Button, onClick = onClick).semantics { contentDescription = label },
        contentAlignment = Alignment.Center,
    ) {
        Canvas(Modifier.size(22.dp)) {
            val u = size.width / 24
            fun bar(x: Float, w: Float) = drawRect(ink, Offset(x * u, 4 * u), Size(w * u, 16 * u))
            fun triangle(from: Float, to: Float) = drawPath(Path().apply {
                moveTo(from * u, 4 * u); lineTo(to * u, 12 * u); lineTo(from * u, 20 * u); close()
            }, ink)
            when (key) {
                Key.Play -> triangle(6f, 20f)
                Key.Pause -> { bar(6f, 4.5f); bar(13.5f, 4.5f) }
                Key.Next -> { triangle(4f, 16f); bar(17f, 3f) }
                Key.Previous -> { triangle(20f, 8f); bar(4f, 3f) }
            }
        }
    }
}

@Composable
private fun MusicCard(m: NowPlaying, cover: ImageBitmap?, ask: (String, JSONObject.() -> Unit) -> Unit) = Stack {
    fun act(action: String) = ask("music") { put("action", action) }
    Row(verticalAlignment = Alignment.CenterVertically) {
        if (cover != null) {
            Image(cover, null, Modifier.size(64.dp).clip(Palette.skin.inner(12)), contentScale = ContentScale.Crop)
            Spacer(Modifier.width(12.dp))
        }
        Column(Modifier.weight(1f)) {
            Text(m.title.ifBlank { m.player }, color = Palette.text, fontSize = 16.sp, fontWeight = FontWeight.SemiBold, maxLines = 2, overflow = TextOverflow.Ellipsis)
            Text(listOf(m.artist, m.player).filter { it.isNotBlank() }.joinToString(" · "), color = Palette.dim, fontSize = 13.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
        }
    }
    if (m.length > 0) {
        LiveSlider((m.position.toFloat() / m.length).coerceIn(0f, 1f), stringResource(R.string.position), enabled = m.canSeek, live = false) { ask("music") { put("action", "seek"); put("to", (it * m.length).toLong()) } }
        Row {
            Text(Timers.clock(m.position / 1000), color = Palette.faint, fontSize = 11.sp, modifier = Modifier.weight(1f))
            Text(Timers.clock(m.length / 1000), color = Palette.faint, fontSize = 11.sp)
        }
    }
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(16.dp, Alignment.CenterHorizontally), verticalAlignment = Alignment.CenterVertically) {
        MediaKey(Key.Previous, stringResource(R.string.previous)) { act("previous") }
        if (m.playing) MediaKey(Key.Pause, stringResource(R.string.pause), big = true) { act("playPause") }
        else MediaKey(Key.Play, stringResource(R.string.play), big = true) { act("playPause") }
        MediaKey(Key.Next, stringResource(R.string.next)) { act("next") }
    }
}

/**
 * A slider on something of the computer's: it stays where you put it until the
 * computer has caught up. [live] sends while you drag, a few times a second.
 */
@Composable
private fun LiveSlider(value: Float, label: String, enabled: Boolean = true, live: Boolean = true, onSend: (Float) -> Unit) {
    var held by remember { mutableStateOf<Float?>(null) }
    var dropped by remember { mutableIntStateOf(0) }
    var sentAt by remember { mutableLongStateOf(0L) }
    var last by remember { mutableFloatStateOf(0f) }
    LaunchedEffect(dropped) {
        if (dropped > 0) {
            delay(2_500)
            held = null
        }
    }
    Slider(
        value = held ?: value, enabled = enabled, modifier = Modifier.fillMaxWidth().height(36.dp).semantics { contentDescription = label },
        colors = SliderDefaults.colors(thumbColor = Palette.accent, activeTrackColor = Palette.accent, inactiveTrackColor = Palette.line),
        onValueChange = {
            held = it
            last = it
            val now = System.currentTimeMillis()
            if (live && now - sentAt > 200) {
                sentAt = now
                onSend(it)
            }
        },
        onValueChangeFinished = {
            onSend(last)
            dropped++
        },
    )
}

@Composable
private fun SoundCard(d: Desk, ask: (String, JSONObject.() -> Unit) -> Unit) = Stack {
    if (d.hasSound) {
        CardTitle(stringResource(R.string.volume)) { Text(if (d.muted) stringResource(R.string.muted) else "\u2066${d.volume} %\u2069", color = Palette.dim, fontSize = 13.sp) }
        LiveSlider(d.volume.coerceAtMost(100) / 100f, stringResource(R.string.volume)) { ask("sound") { put("volume", (it * 100).toInt()) } }
    }
    if (d.hasBrightness) {
        CardTitle(stringResource(R.string.brightness)) { Text("\u2066${d.brightness} %\u2069", color = Palette.dim, fontSize = 13.sp) }
        LiveSlider(d.brightness / 100f, stringResource(R.string.brightness)) { ask("screen") { put("brightness", (it * 100).toInt().coerceAtLeast(1)) } }
    }
    Pills(buildList {
        if (d.hasSound) add(stringResource(if (d.muted) R.string.unmute_sound else R.string.mute_sound) to { ask("sound") { put("muted", !d.muted) } })
        add(stringResource(if (d.micMuted) R.string.unmute_mic else R.string.mute_mic) to { ask("sound") { put("micMuted", !d.micMuted) } })
    })
}

// ---------------------------------------------------------------- the machine

@Composable
private fun MachineCard(d: Desk, ask: (String, JSONObject.() -> Unit) -> Unit) {
    var confirm by remember { mutableStateOf(false) }
    Stack {
        CardTitle(stringResource(R.string.computer)) { Text(d.uptime, color = Palette.faint, fontSize = 12.sp) }
        @Composable
        fun Meter(label: String, percent: Int, color: Color) {
            Row { Text(label, color = Palette.text, fontSize = 13.sp, modifier = Modifier.weight(1f)); Text("\u2066$percent %\u2069", color = Palette.dim, fontSize = 13.sp) }
            Gauge(percent / 100f, color)
        }
        fun load(p: Int) = if (p >= 90) Palette.bad else if (p >= 70) Palette.warn else Palette.good
        if (d.hasBattery) Meter(
            stringResource(if (d.charging) R.string.battery_charging else R.string.battery), d.battery,
            if (d.battery <= 15 && !d.charging) Palette.bad else Palette.good,
        )
        Meter(stringResource(R.string.cpu), d.cpu, load(d.cpu))
        Meter(stringResource(R.string.memory), d.memory, load(d.memory))
        if (d.gpu >= 0) Meter(stringResource(R.string.gpu), d.gpu, load(d.gpu))
        HorizontalDivider(color = Palette.line)
        SwitchRow(stringResource(R.string.keep_awake), stringResource(R.string.keep_awake_about), d.keepAwake) { on ->
            ask("power") { put("action", "keepAwake"); put("on", on) }
        }
        Pills(listOf(
            stringResource(R.string.lock) to { ask("power") { put("action", "lock") } },
            stringResource(R.string.sleep) to { confirm = true },
        ))
    }
    // Asleep, the computer no longer answers the phone: say so first.
    if (confirm) AlertDialog(
        onDismissRequest = { confirm = false },
        title = { Text(stringResource(R.string.sleep_title)) }, text = { Text(stringResource(R.string.sleep_about)) },
        confirmButton = { TextButton(onClick = { confirm = false; ask("power") { put("action", "sleep") } }) { Text(stringResource(R.string.sleep), color = Palette.bad) } },
        dismissButton = { TextButton(onClick = { confirm = false }) { Text(stringResource(R.string.cancel)) } },
    )
}

// ---------------------------------------------------------------- timers

/** The computer's clock, ticking while [on]. */
@Composable
private fun rememberClock(on: Boolean, skew: Long): Long {
    var now by remember { mutableLongStateOf(System.currentTimeMillis()) }
    LaunchedEffect(on) {
        now = System.currentTimeMillis()
        while (on) {
            delay(500)
            now = System.currentTimeMillis()
        }
    }
    return now + skew
}

@Composable
private fun TimersCard(t: Timers, skew: Long, ask: (String, JSONObject.() -> Unit) -> Unit) = Stack {
    val now = rememberClock(t.ticking, skew)
    var adding by rememberSaveable { mutableStateOf(false) }
    fun act(action: String, body: JSONObject.() -> Unit = {}) = ask("timer") { put("action", action); body() }

    @Composable
    fun Running(name: String, left: Long, going: Boolean, actions: List<Pair<String, () -> Unit>>) = Row(verticalAlignment = Alignment.CenterVertically) {
        Column(Modifier.weight(1f)) {
            Text(name, color = Palette.dim, fontSize = 13.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
            Text(Timers.clock(left), color = if (going) Palette.text else Palette.faint, fontSize = 26.sp, fontWeight = FontWeight.Bold, fontFamily = Palette.mono)
        }
        for ((label, go) in actions) TextButton(onClick = go) { Text(label, color = Palette.accent) }
    }

    CardTitle(stringResource(R.string.timers))
    val pause = stringResource(R.string.pause)
    val resume = stringResource(R.string.resume)
    val stop = stringResource(R.string.stop)
    if (t.focusOn) Running(
        stringResource(if (t.onBreak) R.string.focus_break else R.string.focus_round, t.round, t.rounds),
        if (t.focusEnd > 0) Timers.left(t.focusEnd, now) else t.focusLeft.toLong(), t.focusEnd > 0,
        listOf((if (t.focusEnd > 0) pause else resume) to { act(if (t.focusEnd > 0) "focusPause" else "focus") }, stop to { act("focusStop") }),
    )
    if (t.timerOn) Running(
        stringResource(R.string.timer), if (t.timerEnd > 0) Timers.left(t.timerEnd, now) else t.timerLeft.toLong(), t.timerEnd > 0,
        listOf((if (t.timerEnd > 0) pause else resume) to { act(if (t.timerEnd > 0) "pause" else "start") }, stop to { act("reset") }),
    )
    for (n in t.named) Running(n.name, Timers.left(n.end, now), true, listOf(stop to { act("remove") { put("id", n.id) } }))
    if (!t.focusOn && !t.timerOn && t.named.isEmpty()) Text(stringResource(R.string.timers_about), color = Palette.dim, fontSize = 13.sp)
    Pills(buildList {
        if (!t.focusOn) add(stringResource(R.string.focus_start) to { act("focus") })
        for (m in listOf(5, 10, 25)) add(stringResource(R.string.minutes, m) to { act("set") { put("seconds", m * 60) } })
        add(stringResource(R.string.timer_named) to { adding = !adding })
    })
    if (adding) {
        var name by rememberSaveable { mutableStateOf("") }
        var minutes by rememberSaveable { mutableStateOf("15") }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            OutlinedTextField(name, { name = it }, Modifier.weight(1f), singleLine = true, label = { Text(stringResource(R.string.timer_name)) })
            OutlinedTextField(minutes, { v -> minutes = v.filter(Char::isDigit).take(4) }, Modifier.width(84.dp), singleLine = true, label = { Text(stringResource(R.string.minutes_short)) })
        }
        Button(shape = Palette.button, enabled = (minutes.toIntOrNull() ?: 0) > 0, onClick = {
            act("add") { put("name", name.trim()); put("minutes", minutes.toInt()) }
            name = ""
            adding = false
        }) { Text(stringResource(R.string.start)) }
    }
}

// ---------------------------------------------------------------- notes, shelf, recap

@Composable
private fun NotesCard(d: Desk, state: NiloState, ask: (String, JSONObject.() -> Unit) -> Unit) = Stack {
    var text by rememberSaveable { mutableStateOf("") }
    var all by rememberSaveable { mutableStateOf(false) }
    CardTitle(stringResource(R.string.notes))
    OutlinedTextField(
        text, { text = it }, Modifier.fillMaxWidth(), placeholder = { Text(stringResource(R.string.note_hint)) }, maxLines = 5,
        trailingIcon = { MicButton { text = text.plusSaid(it) } },
    )
    if (text.isNotBlank()) Button(shape = Palette.button, onClick = { ask("note") { put("text", text.trim()) }; text = "" }) { Text(stringResource(R.string.note_keep)) }
    for (n in if (all) d.notes else d.notes.take(3)) Row(verticalAlignment = Alignment.CenterVertically) {
        Column(Modifier.weight(1f)) {
            Text(n.text, color = Palette.text, fontSize = 14.sp, maxLines = if (all) Int.MAX_VALUE else 3, overflow = TextOverflow.Ellipsis)
            Text(ago(n.at, state.now), color = Palette.faint, fontSize = 11.sp)
        }
        TextButton(onClick = { ask("note") { put("remove", n.at) } }) { Text(stringResource(R.string.remove), color = Palette.dim) }
    }
    if (d.notes.size > 3) TextButton(onClick = { all = !all }) { Text(stringResource(if (all) R.string.show_less else R.string.show_more), color = Palette.accent) }
}

@Composable
private fun ShelfCard(d: Desk, ask: (String, JSONObject.() -> Unit) -> Unit) = Stack {
    CardTitle(stringResource(R.string.shelf))
    for (item in d.shelf.take(8)) Column {
        Text(item.name, color = Palette.text, fontSize = 14.sp, maxLines = 2, overflow = TextOverflow.Ellipsis)
        Row {
            TextButton(onClick = { ask("shelf") { put("action", "copy"); put("id", item.id) } }) { Text(stringResource(R.string.copy_there), color = Palette.accent, fontSize = 13.sp) }
            if (item.isText) CopyButton(item.value)
            TextButton(onClick = { ask("shelf") { put("action", "remove"); put("id", item.id) } }) { Text(stringResource(R.string.remove), color = Palette.dim, fontSize = 13.sp) }
        }
    }
}

@Composable
private fun RecapCard(load: suspend (Int) -> Recap?) {
    var week by rememberSaveable { mutableStateOf(true) }
    var recap by remember { mutableStateOf<Recap?>(null) }
    LaunchedEffect(week) { recap = load(if (week) 7 else 1) ?: recap }
    val r = recap ?: return
    Stack {
        CardTitle(stringResource(R.string.recap))
        Choices(listOf(stringResource(R.string.today), stringResource(R.string.seven_days)), if (week) 1 else 0) { week = it == 1 }
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            @Composable
            fun Figure(value: String, label: String) = Column(Modifier.weight(1f)) {
                Text(value, color = Palette.text, fontSize = 20.sp, fontWeight = FontWeight.Bold, fontFamily = Palette.head)
                Text(label, color = Palette.dim, fontSize = 12.sp, lineHeight = 15.sp)
            }
            Figure("${r.done}", stringResource(R.string.recap_done))
            Figure("${r.prompts}", stringResource(R.string.recap_prompts))
            Figure(hours(r.minutes), stringResource(R.string.recap_time))
        }
        Row {
            Text("+${r.added}", color = Palette.good, fontSize = 13.sp, fontFamily = Palette.mono)
            Spacer(Modifier.width(8.dp))
            Text("−${r.removed}", color = Palette.bad, fontSize = 13.sp, fontFamily = Palette.mono)
        }
        // One bar a day: how long Claude worked for you.
        if (week && r.days.size > 1) {
            val most = r.days.maxOf { it.second }.coerceAtLeast(1)
            Row(Modifier.fillMaxWidth().height(96.dp), horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.Bottom) {
                for ((day, minutes) in r.days) Column(
                    Modifier.weight(1f).semantics(mergeDescendants = true) { contentDescription = "$day: ${hours(minutes)}" },
                    horizontalAlignment = Alignment.CenterHorizontally,
                ) {
                    Box(Modifier.fillMaxWidth().height((3 + 70 * minutes / most).dp).clip(Palette.skin.inner(6)).background(if (minutes > 0) Palette.accent else Palette.line))
                    Text(day, color = Palette.dim, fontSize = 11.sp, maxLines = 1)
                }
            }
        }
        for ((project, minutes) in r.projects) Row {
            Text(project, color = Palette.text, fontSize = 13.sp, modifier = Modifier.weight(1f), maxLines = 1, overflow = TextOverflow.Ellipsis)
            Text(hours(minutes), color = Palette.dim, fontSize = 13.sp)
        }
    }
}

/** "2 h 05", "14 min". */
private fun hours(minutes: Int) = if (minutes >= 60) "${minutes / 60} h ${"${minutes % 60}".padStart(2, '0')}" else "$minutes min"
