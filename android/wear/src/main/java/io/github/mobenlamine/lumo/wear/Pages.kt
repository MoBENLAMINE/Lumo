package io.github.mobenlamine.lumo.wear

import android.content.Context
import android.widget.Toast
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextDecoration
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.compose.LocalLifecycleOwner
import androidx.lifecycle.repeatOnLifecycle
import androidx.wear.compose.foundation.lazy.items
import androidx.wear.compose.foundation.lazy.rememberScalingLazyListState
import androidx.wear.compose.material.Button
import androidx.wear.compose.material.ButtonDefaults
import androidx.wear.compose.material.Chip
import androidx.wear.compose.material.ChipDefaults
import androidx.wear.compose.material.SwipeToDismissBox
import androidx.wear.compose.material.Text
import io.github.mobenlamine.lumo.companion.ui.LumoBot
import io.github.mobenlamine.lumo.companion.ui.LumoStill
import io.github.mobenlamine.lumo.companion.ui.Wardrobe
import io.github.mobenlamine.lumo.companion.ui.Wear
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import org.json.JSONObject

private const val HOME = "home"
internal const val TIMERS = "timers"
internal const val REMOTE = "remote"
internal const val WARDROBE = "wardrobe"
internal const val NEW = "new"
internal const val CHAT = "chat"

internal fun sessionPage(s: WatchSession) = "session:" + s.computer + "/" + s.id

/** The pages, one over the other: a swipe to the right or the watch's Back button goes back, and from the first one, leaves. */
@Composable
internal fun WatchPages(state: WatchState?, onLeave: () -> Unit) {
    var page by rememberSaveable { mutableStateOf(HOME) }
    val list = rememberScalingLazyListState()
    val answered = remember { mutableStateListOf<String>() }
    BackHandler(enabled = page != HOME) { page = HOME }
    key(page) {
        SwipeToDismissBox(onDismissed = { if (page == HOME) onLeave() else page = HOME }) { behind ->
            if (behind) Box(Modifier.fillMaxSize().background(Color(LocalLook.current.bg)))
            else when (page) {
                HOME -> HomePage(state, list, answered) { page = it }
                TIMERS -> TimersPage(state)
                REMOTE -> RemotePage(state)
                WARDROBE -> WardrobePage(state)
                NEW -> NewPage(state)
                CHAT -> ChatPage(state)
                else -> SessionPage(state, state?.sessions?.firstOrNull { sessionPage(it) == page })
            }
        }
    }
}

// Small parts.

/** The way to another page. */
@Composable
internal fun Way(title: String, about: String?, strong: Boolean = false, enabled: Boolean = true, onClick: () -> Unit) = Chip(
    onClick = onClick, enabled = enabled, modifier = Modifier.fillMaxWidth(),
    colors = if (strong) ChipDefaults.primaryChipColors() else ChipDefaults.secondaryChipColors(),
    label = { Text(title, maxLines = 2, overflow = TextOverflow.Ellipsis) },
    secondaryLabel = if (about == null) null else { { Text(about, maxLines = 1, overflow = TextOverflow.Ellipsis) } },
)

@Composable
private fun PageTitle(text: String) =
    Text(text, color = Ink, fontSize = 15.sp, fontWeight = FontWeight.Bold, textAlign = TextAlign.Center, modifier = Modifier.padding(horizontal = 22.dp))

@Composable
private fun Small(text: String, color: Color = Dim) =
    Text(text, color = color, fontSize = 12.sp, textAlign = TextAlign.Center, modifier = Modifier.padding(horizontal = 14.dp))

/** A bar filled to [part], from 0 to 1. */
@Composable
private fun Bar(part: Float, color: Color, modifier: Modifier = Modifier) =
    Box(modifier.fillMaxWidth().height(5.dp).clip(CircleShape).background(Color(LocalLook.current.line))) {
        Box(Modifier.fillMaxWidth(part.coerceIn(0f, 1f)).fillMaxHeight().clip(CircleShape).background(color))
    }

@Composable
internal fun Progress(done: Int, total: Int) = Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
    Bar(done.toFloat() / total, Good, Modifier.weight(1f))
    Text("$done/$total", fontSize = 11.sp, color = Dim)
}

/** How much of the plan is used. */
@Composable
internal fun Plan(name: String, percent: Double) = Column(verticalArrangement = Arrangement.spacedBy(3.dp)) {
    Row {
        Text(name, color = Dim, fontSize = 12.sp, modifier = Modifier.weight(1f))
        Text("${percent.toInt()} %", color = Dim, fontSize = 12.sp)
    }
    Bar((percent / 100).toFloat(), if (percent >= 80) Warn else Color(LocalLook.current.info))
}

private enum class Sign { Play, Pause, Next, Previous, More, Less }

/** A round button with a drawn sign: the watch's fonts would show an emoji. */
@Composable
private fun SignButton(sign: Sign, name: String, strong: Boolean = false, onClick: () -> Unit) {
    val fill = Color(if (strong) LocalLook.current.accent else LocalLook.current.control)
    val ink = over(fill)
    Button(
        onClick = onClick, colors = ButtonDefaults.buttonColors(backgroundColor = fill),
        modifier = Modifier.size(if (strong) ButtonDefaults.DefaultButtonSize else ButtonDefaults.SmallButtonSize).semantics { contentDescription = name },
    ) {
        Canvas(Modifier.size(18.dp)) {
            val u = size.width / 24
            fun bar(x: Float, y: Float, w: Float, h: Float) = drawRect(ink, Offset(x * u, y * u), Size(w * u, h * u))
            fun triangle(from: Float, to: Float) = drawPath(Path().apply {
                moveTo(from * u, 4 * u); lineTo(to * u, 12 * u); lineTo(from * u, 20 * u); close()
            }, ink)
            when (sign) {
                Sign.Play -> triangle(6f, 20f)
                Sign.Pause -> { bar(6f, 4f, 4.5f, 16f); bar(13.5f, 4f, 4.5f, 16f) }
                Sign.Next -> { triangle(4f, 16f); bar(17f, 4f, 3f, 16f) }
                Sign.Previous -> { triangle(20f, 8f); bar(4f, 4f, 3f, 16f) }
                Sign.More -> { bar(3f, 10.5f, 18f, 3f); bar(10.5f, 3f, 3f, 18f) }
                Sign.Less -> bar(3f, 10.5f, 18f, 3f)
            }
        }
    }
}

/** The time, each second while [ticking]. */
@Composable
internal fun rememberNow(ticking: Boolean): Long {
    var now by remember { mutableLongStateOf(System.currentTimeMillis()) }
    LaunchedEffect(ticking) {
        while (true) {
            now = System.currentTimeMillis()
            if (!ticking) break
            delay(1000 - now % 1000)
        }
    }
    return now
}

private fun failed(context: Context) = Toast.makeText(context, R.string.no_answer, Toast.LENGTH_SHORT).show()

/** Sends something to the computer, and says so when it didn't go through. */
@Composable
private fun rememberDo(computer: String, then: suspend () -> Unit = {}): (String, JSONObject.() -> Unit) -> Unit {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    return { what, body ->
        scope.launch {
            if (Phone.ask(context, computer, what, JSONObject().apply(body)) == null) failed(context)
            then()
        }
    }
}

internal class Noted(val said: Int?, val ask: (String) -> Unit)

/** A note, spoken: it lands in the computer's notes. */
@Composable
internal fun rememberNote(computer: String): Noted {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var said by remember { mutableStateOf<Int?>(null) }
    val ask = rememberVoice { text ->
        scope.launch { said = if (Phone.ask(context, computer, "note", JSONObject().put("text", text)) != null) R.string.noted else R.string.no_answer }
    }
    return Noted(said, ask)
}

// The pages.

/** One session: its tasks, its last answer whole, and what comes next. */
@Composable
internal fun SessionPage(state: WatchState?, s: WatchSession?) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var sent by remember(s?.id, s?.text) { mutableStateOf<Int?>(null) }
    val label = stringResource(R.string.dictate)
    fun tell(text: String) {
        if (s == null) return
        scope.launch {
            val body = JSONObject().put("computer", s.computer).put("request", s.id).put("action", "prompt").put("text", text)
            sent = if (Phone.tell(context, body)) R.string.reply_sent else R.string.offline
        }
    }
    val ask = rememberVoice(::tell)
    WatchList {
        if (s == null) {
            item { Small(stringResource(R.string.session_gone)) }
            return@WatchList
        }
        item { PageTitle(s.name.ifEmpty { s.project }) }
        item { Small(s.activity.ifEmpty { s.project }, if (s.failed) Bad else Dim) }
        if (s.added + s.removed > 0 || s.context >= 0) item {
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                if (s.added + s.removed > 0) {
                    Text("+${s.added}", color = Good, fontSize = 12.sp)
                    Text("−${s.removed}", color = Bad, fontSize = 12.sp)
                }
                if (s.context >= 0) Text(stringResource(R.string.context, s.context), color = if (s.context >= 80) Warn else Dim, fontSize = 12.sp)
            }
        }
        if (s.pr.isNotEmpty()) item {
            Small(s.pr, when (s.checks) { "pass" -> Good; "fail" -> Bad; else -> Color(LocalLook.current.info) })
        }
        if (s.tasks.isNotEmpty()) item {
            Column(Modifier.fillMaxWidth().padding(horizontal = 12.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                Progress(s.done, s.tasks.size)
                for (t in s.tasks) Text(
                    t.text, fontSize = 12.sp, color = if (t.status == "in_progress") Ink else Dim,
                    fontWeight = if (t.status == "in_progress") FontWeight.Bold else FontWeight.Normal,
                    textDecoration = if (t.status == "completed") TextDecoration.LineThrough else null,
                )
            }
        }
        if (s.text.isNotBlank() && s.text != s.activity) item {
            Text(s.text, color = Ink, fontSize = 13.sp, lineHeight = 17.sp, modifier = Modifier.fillMaxWidth().padding(horizontal = 12.dp))
        }
        if (s.canTell) {
            item { Way(label, sent?.let { stringResource(it) }, strong = true) { ask(label) } }
            items(state?.replies.orEmpty()) { r -> Way(r, null) { tell(r) } }
        }
    }
}

/** The computer's timers: the ones under way, and new ones. */
@Composable
internal fun TimersPage(state: WatchState?) {
    val t = state?.timers ?: WatchTimers()
    val now = rememberNow(t.next(System.currentTimeMillis()) != null)
    val act = rememberDo(state?.computer.orEmpty())
    fun send(action: String, body: JSONObject.() -> Unit = {}) = act("timer") { put("action", action); body() }
    WatchList {
        item { PageTitle(stringResource(R.string.timers)) }
        if (t.timerOn) item {
            val left = if (t.timerEnd > 0) WatchTimers.left(t.timerEnd, now) else t.timerLeft.toLong()
            Countdown(stringResource(R.string.timer), left, t.timerEnd > 0, { send(if (t.timerEnd > 0) "pause" else "start") }) { send("reset") }
        }
        if (t.round > 0) item {
            val left = if (t.focusEnd > 0) WatchTimers.left(t.focusEnd, now) else t.focusLeft.toLong()
            val name = if (t.onBreak) stringResource(R.string.pause_break) else stringResource(R.string.focus) + " ${t.round}/${t.rounds}"
            Countdown(name, left, t.focusEnd > 0, { send("focusPause") }) { send("focusStop") }
        }
        items(t.named) { n -> Countdown(n.name, WatchTimers.left(n.end, now), true, null) { send("remove") { put("id", n.id) } } }
        if (!t.timerOn) items(listOf(3, 5, 10, 25)) { m -> Way(stringResource(R.string.minutes, m), null) { send("set") { put("seconds", m * 60) } } }
        if (t.round == 0) item { Way(stringResource(R.string.focus), stringResource(R.string.focus_about), strong = true) { send("focus") } }
    }
}

@Composable
private fun Countdown(name: String, left: Long, running: Boolean, onPause: (() -> Unit)?, onStop: () -> Unit) =
    Column(Modifier.fillMaxWidth(), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(4.dp)) {
        Text(name, color = Dim, fontSize = 12.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
        Text(WatchTimers.clock(left), color = if (running) Ink else Dim, fontSize = 30.sp, fontWeight = FontWeight.Bold)
        Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            if (onPause != null) SignButton(if (running) Sign.Pause else Sign.Play, stringResource(if (running) R.string.pause else R.string.play), onClick = onPause)
            Button(onClick = onStop, colors = ButtonDefaults.buttonColors(backgroundColor = Bad), modifier = Modifier.size(ButtonDefaults.SmallButtonSize)) {
                Text("✕", fontSize = 16.sp, color = over(Bad))
            }
        }
    }

/** What the remote shows of the computer. */
internal data class WatchDesk(
    val music: Boolean, val playing: Boolean, val title: String, val artist: String,
    val sound: Boolean, val volume: Int, val muted: Boolean, val screen: Boolean, val brightness: Int,
    val battery: Int, val charging: Boolean, val keepAwake: Boolean, val cpu: Int, val memory: Int,
) {
    companion object {
        fun parse(o: JSONObject): WatchDesk {
            fun part(name: String) = o.optJSONObject(name) ?: JSONObject()
            val m = part("music"); val s = part("sound"); val b = part("screen"); val p = part("power"); val y = part("system")
            return WatchDesk(
                m.optBoolean("available"), m.optBoolean("playing"), m.optString("title"), m.optString("artist"),
                s.optBoolean("has"), s.optInt("volume"), s.optBoolean("muted"), b.optBoolean("has"), b.optInt("brightness"),
                if (p.optBoolean("has")) p.optInt("percent") else -1, p.optBoolean("charging"), p.optBoolean("keepAwake"),
                y.optDouble("cpu", 0.0).toInt(), y.optDouble("memory", 0.0).toInt(),
            )
        }
    }
}

/** The music, the sound, the screen: asked again every few seconds, while the page is up. */
@Composable
private fun RemotePage(state: WatchState?) {
    val context = LocalContext.current
    val computer = state?.computer.orEmpty()
    val owner = LocalLifecycleOwner.current
    var desk by remember { mutableStateOf<WatchDesk?>(null) }
    var missed by remember { mutableIntStateOf(0) }
    suspend fun look() {
        val d = Phone.ask(context, computer, "desk")?.let(WatchDesk::parse)
        if (d == null) missed++ else { desk = d; missed = 0 }
    }
    LaunchedEffect(computer) {
        owner.lifecycle.repeatOnLifecycle(Lifecycle.State.RESUMED) {
            while (true) { look(); delay(4_000) }
        }
    }
    val act = rememberDo(computer) { delay(300); look() }
    RemoteList(state?.computerName.orEmpty(), desk, missed > 1, { desk = it }, act)
}

@Composable
internal fun RemoteList(name: String, desk: WatchDesk?, lost: Boolean, onChange: (WatchDesk) -> Unit, act: (String, JSONObject.() -> Unit) -> Unit) = WatchList {
    item { PageTitle(name) }
    if (desk == null || lost) item { Small(stringResource(if (lost) R.string.no_answer else R.string.looking), if (lost) Warn else Dim) }
    if (desk == null) return@WatchList
    if (desk.music) {
        item {
            Column(horizontalAlignment = Alignment.CenterHorizontally, modifier = Modifier.padding(horizontal = 12.dp)) {
                Text(desk.title, color = Ink, fontSize = 14.sp, fontWeight = FontWeight.Bold, maxLines = 2, overflow = TextOverflow.Ellipsis, textAlign = TextAlign.Center)
                if (desk.artist.isNotBlank()) Text(desk.artist, color = Dim, fontSize = 12.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
            }
        }
        item {
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                SignButton(Sign.Previous, stringResource(R.string.previous)) { act("music") { put("action", "previous") } }
                SignButton(if (desk.playing) Sign.Pause else Sign.Play, stringResource(if (desk.playing) R.string.pause else R.string.play), strong = true) {
                    onChange(desk.copy(playing = !desk.playing))
                    act("music") { put("action", "playPause") }
                }
                SignButton(Sign.Next, stringResource(R.string.next)) { act("music") { put("action", "next") } }
            }
        }
    }
    if (desk.sound) {
        item {
            Level(stringResource(if (desk.muted) R.string.muted else R.string.volume), desk.volume) { v ->
                onChange(desk.copy(volume = v, muted = false))
                act("sound") { put("volume", v); if (desk.muted) put("muted", false) }
            }
        }
        item {
            Way(stringResource(if (desk.muted) R.string.unmute else R.string.mute), null) {
                onChange(desk.copy(muted = !desk.muted))
                act("sound") { put("muted", !desk.muted) }
            }
        }
    }
    if (desk.screen) item {
        Level(stringResource(R.string.brightness), desk.brightness) { v ->
            onChange(desk.copy(brightness = v))
            act("screen") { put("brightness", v) }
        }
    }
    item {
        Way(stringResource(R.string.keep_awake), stringResource(if (desk.keepAwake) R.string.on else R.string.off), strong = desk.keepAwake) {
            onChange(desk.copy(keepAwake = !desk.keepAwake))
            act("power") { put("action", "keepAwake"); put("on", !desk.keepAwake) }
        }
    }
    item { Way(stringResource(R.string.lock), null) { act("power") { put("action", "lock") } } }
    item {
        Column(Modifier.fillMaxWidth().padding(horizontal = 14.dp), verticalArrangement = Arrangement.spacedBy(5.dp)) {
            if (desk.battery >= 0) Plan(stringResource(if (desk.charging) R.string.charging else R.string.battery), desk.battery, Good)
            Plan(stringResource(R.string.cpu), desk.cpu, Good)
            Plan(stringResource(R.string.memory), desk.memory, Good)
        }
    }
}

@Composable
private fun Plan(name: String, percent: Int, color: Color) = Column(verticalArrangement = Arrangement.spacedBy(3.dp)) {
    Row {
        Text(name, color = Dim, fontSize = 12.sp, modifier = Modifier.weight(1f))
        Text("$percent %", color = Dim, fontSize = 12.sp)
    }
    Bar(percent / 100f, color)
}

/** A level from 0 to 100, ten at a time. */
@Composable
private fun Level(name: String, value: Int, onChange: (Int) -> Unit) = Row(
    Modifier.fillMaxWidth().padding(horizontal = 4.dp), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp),
) {
    SignButton(Sign.Less, "$name −") { onChange((value - 10).coerceAtLeast(0)) }
    Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(4.dp), horizontalAlignment = Alignment.CenterHorizontally) {
        Text("$name $value %", color = Dim, fontSize = 11.sp, maxLines = 1)
        Bar(value / 100f, Color(LocalLook.current.accent))
    }
    SignButton(Sign.More, "$name +") { onChange((value + 10).coerceAtMost(100)) }
}

/** Lumo's clothes: a tap, and the computer's Lumo changes too. What is still to earn stays on the phone. */
@Composable
internal fun WardrobePage(state: WatchState?) {
    val worn = state?.worn ?: return WatchList { item { Small(stringResource(R.string.offline)) } }
    val act = rememberDo(state.computer)
    // What was just picked, until the computer says it wears it.
    var picked by remember(worn) { mutableStateOf<Wear?>(null) }
    val head = picked?.head ?: worn.head
    val outfit = picked?.outfit ?: worn.outfit
    fun dress(h: String?, o: String?) {
        picked = Wear(h ?: head, o ?: outfit)
        act("wear") {
            if (h != null) put("head", h)
            if (o != null) put("outfit", o)
        }
    }
    fun shown(h: String) = if (h == Wardrobe.AUTO) "headphones" else h
    fun mine(all: List<Wardrobe.Item>) = all.filter { it.needs <= worn.finished }
    WatchList {
        item { LumoBot("happy", 76.dp, wear = Wear(if (picked == null) worn.worn else shown(head).takeIf { head != Wardrobe.AUTO }.orEmpty(), outfit)) }
        item {
            Way(stringResource(R.string.surprise), null, strong = true) {
                dress(mine(Wardrobe.heads).filter { it.id != head }.random().id, mine(Wardrobe.outfits).filter { it.id != outfit }.random().id)
            }
        }
        item { PageTitle(stringResource(R.string.costumes)) }
        items(mine(Wardrobe.costumes)) { c -> Piece(Wear(c.id, c.id), pieceName(c.id), head == c.id && outfit == c.id) { dress(c.id, c.id) } }
        item { PageTitle(stringResource(R.string.heads)) }
        items(mine(Wardrobe.heads)) { h -> Piece(Wear(shown(h.id), outfit), pieceName(h.id), head == h.id) { dress(h.id, null) } }
        item { PageTitle(stringResource(R.string.outfits)) }
        items(mine(Wardrobe.outfits)) { o -> Piece(Wear(worn.worn, o.id), pieceName(o.id), outfit == o.id) { dress(null, o.id) } }
    }
}

@Composable
private fun Piece(wear: Wear, name: String, on: Boolean, onPick: () -> Unit) = Chip(
    onClick = onPick, modifier = Modifier.fillMaxWidth(), icon = { LumoStill(36.dp, wear) },
    colors = if (on) ChipDefaults.primaryChipColors() else ChipDefaults.secondaryChipColors(),
    label = { Text(name, maxLines = 2, overflow = TextOverflow.Ellipsis) },
)

@Composable
internal fun pieceName(id: String): String = when (id) {
    "goku" -> "Goku"
    "naruto" -> "Naruto"
    "luffy" -> "Luffy"
    "zoro" -> "Zoro"
    "zorowano" -> "Zoro (Wano)"
    else -> stringResource(
        when (id) {
            Wardrobe.AUTO -> R.string.wear_auto
            "" -> R.string.wear_none
            "jellaba" -> R.string.wear_jellaba
            "tarbouche" -> R.string.wear_tarbouche
            "crown" -> R.string.wear_crown
            "lion" -> R.string.wear_lion
            "student" -> R.string.wear_student
            "engineer" -> R.string.wear_engineer
            "military" -> R.string.wear_military
            "headphones" -> R.string.wear_headphones
            "sunglasses" -> R.string.wear_sunglasses
            "wizard" -> R.string.wear_wizard
            "medal" -> R.string.wear_medal
            else -> R.string.wear_astronaut
        }
    )
}

/** A new session: pick the project, then say what Claude should do. */
@Composable
private fun NewPage(state: WatchState?) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val computer = state?.computer.orEmpty()
    var folders by remember { mutableStateOf<List<Pair<String, String>>?>(null) }
    var note by remember { mutableStateOf(R.string.looking) }
    var picked by rememberSaveable { mutableStateOf("") }
    val label = stringResource(R.string.what_to_do)
    fun launch(prompt: String) = scope.launch {
        val done = Phone.ask(context, computer, "launch", JSONObject().put("folder", picked).put("prompt", prompt)) != null
        note = if (done) R.string.started else R.string.no_answer
        if (done) picked = ""
    }
    LaunchedEffect(computer) {
        val all = Phone.ask(context, computer, "folders")?.optJSONArray("folders")?.objects()?.map { it.optString("path") to it.optString("name") }
        folders = all
        note = if (all == null) R.string.no_answer else if (all.isEmpty()) R.string.no_folders else R.string.pick_project
    }
    val ask = rememberVoice { launch(it) }
    WatchList {
        item { PageTitle(stringResource(R.string.new_session)) }
        item { Small(stringResource(note)) }
        for ((path, name) in folders.orEmpty().take(12)) {
            item { Way(name, null, strong = path == picked) { picked = path } }
            if (path == picked) {
                item { Way(label, null) { ask(label) } }
                item { Way(stringResource(R.string.open_empty), null) { launch("") } }
            }
        }
    }
}

internal data class Said(val mine: Boolean, val text: String)

/** The island's chat, by voice. */
@Composable
private fun ChatPage(state: WatchState?) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val computer = state?.computer.orEmpty()
    var said by remember { mutableStateOf<List<Said>>(emptyList()) }
    var busy by remember { mutableStateOf(true) }
    var lost by remember { mutableStateOf(false) }
    suspend fun ask(body: JSONObject) {
        val o = Phone.ask(context, computer, "chat", body)
        lost = o == null
        busy = o?.optBoolean("busy") == true
        if (o != null) said = o.optJSONArray("messages").objects().map { Said(it.optBoolean("mine"), it.optString("text")) }
    }
    // While Claude answers, look again.
    LaunchedEffect(busy) {
        while (busy) { ask(JSONObject()); delay(1_500) }
    }
    ChatList(said, busy, lost, { text ->
        said = said + Said(true, text)
        scope.launch { ask(JSONObject().put("text", text)) }
    }) { scope.launch { ask(JSONObject().put("action", "clear")) } }
}

@Composable
internal fun ChatList(said: List<Said>, busy: Boolean, lost: Boolean, onSay: (String) -> Unit, onClear: () -> Unit) {
    val label = stringResource(R.string.your_question)
    val ask = rememberVoice(onSay)
    WatchList {
        item { PageTitle(stringResource(R.string.chat)) }
        items(said) { m ->
            Text(
                m.text, color = Ink, fontSize = 13.sp, lineHeight = 17.sp,
                modifier = Modifier.fillMaxWidth().padding(start = if (m.mine) 22.dp else 0.dp)
                    .clip(RoundedCornerShape(12.dp)).background(Color(if (m.mine) LocalLook.current.control else LocalLook.current.card)).padding(10.dp),
            )
        }
        if (busy) item { Small(stringResource(R.string.answering)) }
        if (lost) item { Small(stringResource(R.string.no_answer), Warn) }
        item { Way(label, null, strong = true, enabled = !busy) { ask(label) } }
        if (said.isNotEmpty() && !busy) item { Way(stringResource(R.string.chat_new), null, onClick = onClear) }
    }
}
