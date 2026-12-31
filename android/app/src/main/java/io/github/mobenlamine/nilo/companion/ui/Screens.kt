package io.github.mobenlamine.nilo.companion.ui

import androidx.compose.ui.text.style.TextDirection
import androidx.compose.ui.text.TextStyle
import android.app.TimePickerDialog
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.PowerManager
import android.provider.Settings as AndroidSettings
import android.text.format.DateFormat
import androidx.activity.compose.BackHandler
import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.tween
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideInVertically
import androidx.compose.animation.slideOutHorizontally
import androidx.compose.animation.togetherWith
import androidx.compose.foundation.border
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.ime
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyRow
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material.icons.filled.Add
import androidx.compose.material.icons.filled.Refresh
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.FilterChip
import androidx.compose.material3.FilterChipDefaults
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.pulltorefresh.PullToRefreshBox
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.RadioButton
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.VerticalDivider
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.res.pluralStringResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import io.github.mobenlamine.nilo.companion.BuildConfig
import io.github.mobenlamine.nilo.companion.CompanionService
import io.github.mobenlamine.nilo.companion.Computer
import io.github.mobenlamine.nilo.companion.FileDiff
import io.github.mobenlamine.nilo.companion.History
import io.github.mobenlamine.nilo.companion.Link
import io.github.mobenlamine.nilo.companion.Look
import io.github.mobenlamine.nilo.companion.Looks
import io.github.mobenlamine.nilo.companion.Nilo
import io.github.mobenlamine.nilo.companion.NiloState
import io.github.mobenlamine.nilo.companion.Notifier
import io.github.mobenlamine.nilo.companion.Prefs
import io.github.mobenlamine.nilo.companion.R
import io.github.mobenlamine.nilo.companion.Request
import io.github.mobenlamine.nilo.companion.PullRequest
import io.github.mobenlamine.nilo.companion.Session
import io.github.mobenlamine.nilo.companion.Worn
import kotlinx.coroutines.launch
import org.json.JSONObject

/** What the pairing screen needs from the activity. */
class PairActions(
    val scan: () -> Unit,
    val pairLink: (String) -> Unit,
    val busy: Boolean,
    val error: String?,
    /** The pairing screen is open to add one more computer. */
    val adding: Boolean = false,
    val setAdding: (Boolean) -> Unit = {},
)

private enum class Page { Home, Settings, History, Desk, Wardrobe, Sessions, Chat }

@Composable
fun NiloScreen(pair: PairActions) {
    val computers by Nilo.computers.collectAsStateWithLifecycle()
    val selectedId by Nilo.selected.collectAsStateWithLifecycle()
    var page by rememberSaveable { mutableStateOf(Page.Home) }
    var openSession by rememberSaveable { mutableStateOf<String?>(null) }

    val selected = computers.firstOrNull { it.id == selectedId } ?: computers.firstOrNull()
    val worn = selected?.let { wornBy(it) }
    // Every Nilo in the app is dressed like the computer's.
    CompositionLocalProvider(LocalWear provides (worn?.let { Wear(it.worn, it.outfit) } ?: Wear())) {
    LookFrame(Palette.skin, Modifier.safeDrawingPadding()) {
        BoxWithConstraints {
            // The bar steps aside for the keyboard, and for a session that fills the phone.
            val typing = WindowInsets.ime.getBottom(LocalDensity.current) > 0
            val reading = page == Page.Home && maxWidth < 840.dp && selected != null && isOpen(selected, openSession)
            val bar = selected != null && !pair.adding && !typing && !reading
            Column(Modifier.fillMaxSize()) {
            Box(Modifier.weight(1f)) {
            val screen = when {
                selected == null -> "pair"
                pair.adding -> "add"
                page == Page.Settings -> "settings"
                page == Page.History -> "history"
                page != Page.Home -> page.name + ":" + selected.id
                else -> "home:" + selected.id
            }
            // Pages slide in from the side, and back.
            AnimatedContent(
                screen,
                transitionSpec = {
                    val forward = depth(targetState) >= depth(initialState)
                    val dir = if (forward) 1 else -1
                    (slideInHorizontally(tween(260)) { it * dir / 4 } + fadeIn(tween(260))) togetherWith
                        (slideOutHorizontally(tween(200)) { -it * dir / 4 } + fadeOut(tween(200)))
                },
                label = "screen",
            ) { target ->
                when {
                    target == "pair" -> PairScreen(pair, onCancel = null)
                    target == "add" -> {
                        BackHandler { pair.setAdding(false) }
                        PairScreen(pair, onCancel = { pair.setAdding(false) })
                    }
                    target == "settings" -> {
                        BackHandler { page = Page.Home }
                        SettingsScreen(computers, onAdd = { pair.setAdding(true) }) { page = Page.Home }
                    }
                    target == "history" -> {
                        BackHandler { page = Page.Home }
                        HistoryScreen { page = Page.Home }
                    }
                    else -> {
                        val c = computers.firstOrNull { target.endsWith(":" + it.id) }
                        if (c != null) key(c.id) {
                            val state by c.state.collectAsStateWithLifecycle()
                            when (target.substringBefore(":")) {
                                Page.Desk.name -> {
                                    BackHandler { page = Page.Home }
                                    DeskScreen(c.id, c.name, state, { page = Page.Wardrobe }, { page = Page.Sessions }) { page = Page.Chat }
                                }
                                Page.Wardrobe.name -> {
                                    BackHandler { page = Page.Desk }
                                    state?.let { s -> s.wear?.let { WardrobeScreen(c.id, c.name, s.mood, it) { page = Page.Desk } } }
                                }
                                Page.Sessions.name -> {
                                    BackHandler { page = Page.Desk }
                                    SessionsScreen(c.id, onStarted = { openSession = null; page = Page.Home }) { page = Page.Desk }
                                }
                                Page.Chat.name -> {
                                    BackHandler { page = Page.Desk }
                                    ChatScreen(c.id) { page = Page.Desk }
                                }
                                else -> Home(c, computers, openSession) { openSession = it }
                            }
                        }
                    }
                }
            }
            }
            if (bar) LookNav(
                listOf(stringResource(R.string.agents), stringResource(R.string.pc), stringResource(R.string.history), stringResource(R.string.settings)),
                when (page) { Page.Home -> 0; Page.History -> 2; Page.Settings -> 3; else -> 1 },
            ) { page = when (it) { 0 -> Page.Home; 1 -> Page.Desk; 2 -> Page.History; else -> Page.Settings } }
            }
        }
    }
    }
}

/** How far from the first page a screen is, so that going back slides back. */
private fun depth(screen: String) = when (screen.substringBefore(":")) {
    "pair", "home" -> 0
    Page.Desk.name -> 1
    "history" -> 2
    else -> 3
}

@Composable
private fun wornBy(c: Computer): Worn? {
    val state by c.state.collectAsStateWithLifecycle()
    return state?.wear
}

@Composable
private fun isOpen(c: Computer, session: String?): Boolean {
    val state by c.state.collectAsStateWithLifecycle()
    return session != null && state?.sessions.orEmpty().any { it.id == session }
}

/** The list, and the open session beside it on a wide screen or over it on a phone. */
@Composable
private fun Home(c: Computer, all: List<Computer>, openSession: String?, onSession: (String?) -> Unit) {
    val state by c.state.collectAsStateWithLifecycle()
    val link by c.link.collectAsStateWithLifecycle()
    val waiting = allRequests(all)
    val session = state?.sessions?.firstOrNull { it.id == openSession }
    BoxWithConstraints {
        val wide = maxWidth >= 840.dp
        if (wide) {
            Row(Modifier.fillMaxSize()) {
                Box(Modifier.weight(1f)) {
                    HomeScreen(c, all, state, link, waiting, onSession = onSession)
                }
                VerticalDivider(color = Palette.line)
                Box(Modifier.weight(1.2f)) {
                    if (session != null) SessionScreen(c.id, session, state!!.now, state!!.pullRequests[session.cwd], showBack = false) { onSession(null) }
                    else Text(
                        stringResource(R.string.pick_session), color = Palette.faint, fontSize = 15.sp,
                        modifier = Modifier.align(Alignment.Center).padding(32.dp), textAlign = TextAlign.Center,
                    )
                }
            }
        } else {
            AnimatedContent(
                session?.id,
                transitionSpec = {
                    val opening = targetState != null
                    (slideInHorizontally(tween(260)) { if (opening) it / 3 else -it / 3 } + fadeIn(tween(260))) togetherWith
                        (slideOutHorizontally(tween(200)) { if (opening) -it / 4 else it / 4 } + fadeOut(tween(200)))
                },
                label = "session",
            ) { id ->
                val open = state?.sessions?.firstOrNull { it.id == id }
                if (open != null) {
                    BackHandler { onSession(null) }
                    SessionScreen(c.id, open, state!!.now, state!!.pullRequests[open.cwd], showBack = true) { onSession(null) }
                } else {
                    HomeScreen(c, all, state, link, waiting, onSession = onSession)
                }
            }
        }
    }
}

/** Every request waiting on you, on any paired computer. */
@Composable
private fun allRequests(all: List<Computer>): List<Pair<Computer, Request>> {
    val out = mutableListOf<Pair<Computer, Request>>()
    for (c in all) key(c.id) {
        val s by c.state.collectAsStateWithLifecycle()
        s?.requests?.forEach { out += c to it }
    }
    return out
}

// ---------------------------------------------------------------- pairing

@Composable
private fun PairScreen(pair: PairActions, onCancel: (() -> Unit)?) {
    var paste by remember { mutableStateOf("") }
    var showPaste by remember { mutableStateOf(false) }
    Column(
        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.spacedBy(16.dp),
    ) {
        if (onCancel != null) Row(Modifier.fillMaxWidth()) {
            IconButton(onClick = onCancel) { Icon(Icons.AutoMirrored.Filled.ArrowBack, stringResource(R.string.back), tint = Palette.text) }
        } else Spacer(Modifier.height(24.dp))
        Mascot("idle", 180.dp)
        Text(
            stringResource(if (onCancel != null) R.string.add_computer else R.string.pair_title), fontSize = 26.sp,
            fontWeight = FontWeight.Bold, color = Palette.text, textAlign = TextAlign.Center,
            modifier = Modifier.semantics { heading() },
        )
        Text(stringResource(R.string.pair_subtitle), color = Palette.dim, fontSize = 15.sp, textAlign = TextAlign.Center)
        LookCard(Modifier.widthIn(max = 560.dp)) {
            Column(Modifier.padding(18.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
                for ((i, step) in listOf(R.string.pair_step1, R.string.pair_step2, R.string.pair_step3).withIndex()) {
                    Row(verticalAlignment = Alignment.Top, modifier = Modifier.semantics(mergeDescendants = true) {}) {
                        Box(
                            Modifier.size(24.dp).clip(RoundedCornerShape(50)).background(Palette.accent.copy(alpha = 0.2f)),
                            contentAlignment = Alignment.Center,
                        ) { Text("${i + 1}", color = Palette.accent, fontSize = 13.sp, fontWeight = FontWeight.Bold) }
                        Spacer(Modifier.width(12.dp))
                        Text(stringResource(step), color = Palette.text, fontSize = 14.sp, lineHeight = 20.sp)
                    }
                }
            }
        }
        if (pair.busy) {
            CircularProgressIndicator(color = Palette.accent)
            Text(stringResource(R.string.pairing_now), color = Palette.dim)
        } else {
            Button(shape = Palette.button, onClick = pair.scan, modifier = Modifier.widthIn(max = 560.dp).fillMaxWidth().height(52.dp)) {
                Text(stringResource(R.string.scan_code), fontSize = 16.sp, fontWeight = FontWeight.Bold)
            }
            TextButton(onClick = { showPaste = !showPaste }) { Text(stringResource(R.string.paste_link), color = Palette.dim) }
            if (showPaste) {
                OutlinedTextField(
                    value = paste, onValueChange = { paste = it }, modifier = Modifier.widthIn(max = 560.dp).fillMaxWidth(),
                    placeholder = { Text("nilo://pair?…") }, singleLine = true,
                )
                OutlinedButton(shape = Palette.button, onClick = { pair.pairLink(paste) }, enabled = paste.isNotBlank()) { Text(stringResource(R.string.pair)) }
            }
        }
        pair.error?.let { Text(it, color = Palette.bad, textAlign = TextAlign.Center, fontSize = 14.sp) }
    }
}

// ---------------------------------------------------------------- home

@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun HomeScreen(
    c: Computer, all: List<Computer>, state: NiloState?, link: Link, waiting: List<Pair<Computer, Request>>,
    onSession: (String) -> Unit,
) {
    val pairing by c.pairing.collectAsStateWithLifecycle()
    val name = state?.name?.ifEmpty { null } ?: pairing.name
    val many = all.size > 1
    var filter by rememberSaveable { mutableStateOf(Filter.All) }
    var refreshing by remember { mutableStateOf(false) }
    val scope = rememberCoroutineScope()
    // Pull down: try every computer again now.
    PullToRefreshBox(
        isRefreshing = refreshing,
        onRefresh = {
            refreshing = true
            Nilo.retry()
            scope.launch { kotlinx.coroutines.delay(900); refreshing = false }
        },
        modifier = Modifier.fillMaxSize(),
    ) {
    LazyColumn(
        Modifier.fillMaxSize(),
        contentPadding = PaddingValues(16.dp),
        verticalArrangement = Arrangement.spacedBy(Palette.skin.gap),
    ) {
        item {
            LookHeader { text, dim ->
                Column(Modifier.weight(1f).semantics(mergeDescendants = true) {}) {
                    Text(name, fontSize = 22.sp, fontWeight = FontWeight.Bold, fontFamily = Palette.head, color = text, modifier = Modifier.semantics { heading() })
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Dot(linkColor(link))
                        Spacer(Modifier.width(6.dp))
                        Text(linkText(link, name), color = dim, fontSize = 13.sp)
                    }
                }
                if (link != Link.Online && link != Link.Connecting) IconButton(onClick = { Nilo.retry() }) {
                    Icon(Icons.Default.Refresh, stringResource(R.string.retry), tint = dim)
                }
            }
        }
        if (many) item { ComputerChips(all, c.id) }
        item { Hero(state, link, waiting.size) }
        // At this pace the plan won't last until it starts again.
        if (link == Link.Online && state != null) {
            val out = state.fiveHourRunsOut.takeIf { it > 0 }?.let { R.string.runs_out_five to it }
                ?: state.sevenDayRunsOut.takeIf { it > 0 }?.let { R.string.runs_out_seven to it }
            if (out != null) item(key = "forecast") { Banner(stringResource(out.first, moment(LocalContext.current, out.second * 1000 - state.skew))) }
        }
        when (link) {
            Link.Rejected -> item { Banner(stringResource(R.string.rejected_help)) }
            Link.Outdated -> item { Banner(stringResource(R.string.outdated_help)) }
            Link.Offline -> if (state == null) item { Banner(stringResource(R.string.offline_help)) }
            else -> {}
        }

        if (waiting.isNotEmpty()) {
            item { Section(stringResource(R.string.needs_you)) }
            items(waiting, key = { (comp, r) -> "r" + comp.id + r.id }) { (comp, r) ->
                Box(Modifier.animateItem()) { RequestCard(comp.id, r, computer = if (many) comp.name else null) }
            }
        }
        val allSessions = state?.sessions.orEmpty()
        val sessions = allSessions.filter { filter.keeps(it.status) }
        if (state != null) item(key = "sessions") {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Section(stringResource(R.string.sessions))
                Spacer(Modifier.weight(1f))
            }
        }
        // All / Working / Waiting / Finished, once there are enough sessions to sort.
        if (allSessions.size > 2) item(key = "filters") {
            Row(Modifier.horizontalScroll(rememberScrollState()), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                for (f in Filter.entries) {
                    val n = allSessions.count { f.keeps(it.status) }
                    FilterChip(
                        selected = filter == f, onClick = { filter = f },
                        label = { Text("${stringResource(f.label)} · $n") },
                        shape = Palette.skin.chipShape, colors = FilterChipDefaults.filterChipColors(
                            selectedContainerColor = Palette.accent.copy(alpha = 0.2f), selectedLabelColor = Palette.text, labelColor = Palette.dim,
                        ),
                    )
                }
            }
        }
        if (state != null && sessions.isEmpty()) item(key = "empty") {
            Column(Modifier.fillMaxWidth().padding(vertical = 12.dp), horizontalAlignment = Alignment.CenterHorizontally) {
                Mascot("sleeping", 72.dp)
                Spacer(Modifier.height(6.dp))
                Text(
                    stringResource(if (allSessions.isEmpty()) R.string.no_sessions else R.string.no_sessions_here),
                    color = Palette.dim, fontSize = 14.sp, textAlign = TextAlign.Center,
                )
            }
        }
        items(sessions, key = { "s" + it.id }) { s ->
            Box(Modifier.animateItem()) { SessionRow(s, state!!.now) { onSession(s.id) } }
        }
    }
    }
}

/** Which sessions the list shows. */
private enum class Filter(val label: Int) {
    All(R.string.filter_all), Working(R.string.filter_working), Waiting(R.string.filter_waiting), Finished(R.string.filter_finished);

    fun keeps(status: String) = when (this) {
        All -> true
        Working -> status == "working"
        Waiting -> status == "waiting"
        Finished -> status == "done" || status == "error" || status == "idle"
    }
}

/** One chip per computer, with how many requests wait there. */
@Composable
private fun ComputerChips(all: List<Computer>, selected: String) {
    Row(Modifier.horizontalScroll(rememberScrollState()), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        for (c in all) key(c.id) {
            val s by c.state.collectAsStateWithLifecycle()
            val l by c.link.collectAsStateWithLifecycle()
            val n = s?.requests?.size ?: 0
            FilterChip(
                selected = c.id == selected,
                onClick = { Nilo.selected.value = c.id },
                label = { Text(if (n > 0) "${c.name} · $n" else c.name) },
                leadingIcon = { Dot(linkColor(l)) },
                shape = Palette.skin.chipShape, colors = FilterChipDefaults.filterChipColors(
                    selectedContainerColor = Palette.accent.copy(alpha = 0.2f),
                    selectedLabelColor = Palette.text,
                    labelColor = Palette.dim,
                ),
            )
        }
    }
}

/** Nilo, what he's on now, and the plan usage. It glows in the colour of his mood and grows with its news. */
@Composable
private fun Hero(state: NiloState?, link: Link, waiting: Int) {
    val mood = if (link == Link.Online) state?.mood ?: "idle" else "sad"
    val glow by animateColorAsState(if (waiting > 0) Palette.warn else Palette.mood(mood), tween(500), label = "glow")
    val usage = state?.usage?.takeIf { it.has }
    val now = state?.now ?: 0L
    LookHero(
        mood, waiting > 0, glow, planets = state?.sessions.orEmpty().map { Palette.status(it.status) },
        usage = usage?.let { u ->
            { ink ->
                Row(horizontalArrangement = Arrangement.spacedBy(24.dp)) {
                    UsageRing(stringResource(R.string.five_hours), u.fiveHour, u.fiveHourReset, now, ink)
                    UsageRing(stringResource(R.string.seven_days), u.sevenDay, u.sevenDayReset, now, ink)
                }
            }
        },
    ) { ink ->
        Column(Modifier.semantics(mergeDescendants = true) {}) {
            val headline = when {
                link != Link.Online && state == null -> stringResource(R.string.link_connecting)
                state == null -> ""
                state.headline.isNotBlank() -> state.headline
                else -> stringResource(R.string.all_quiet)
            }
            AnimatedContent(
                headline,
                transitionSpec = { (fadeIn(tween(250)) + slideInVertically { it / 3 }) togetherWith fadeOut(tween(150)) },
                label = "headline",
            ) { h ->
                Text(
                    h, color = ink.text, fontSize = 18.sp, fontWeight = FontWeight.SemiBold, fontFamily = Palette.head,
                    maxLines = 3, overflow = TextOverflow.Ellipsis,
                )
            }
            if (!state?.headlineProject.isNullOrBlank())
                Text(state!!.headlineProject, color = Palette.parse(state.headlineColor, ground = ink.ground), fontSize = 13.sp)
            if (waiting > 0) {
                Spacer(Modifier.height(6.dp))
                Text(
                    pluralStringResource(R.plurals.status_waiting, waiting, waiting),
                    color = Color(0xFF1B1200), fontSize = 12.sp, fontWeight = FontWeight.Bold,
                    modifier = Modifier.clip(Palette.skin.chipShape).background(Color(0xFFF5C451)).padding(horizontal = 10.dp, vertical = 3.dp),
                )
            } else {
                val working = state?.sessions?.count { it.status == "working" } ?: 0
                if (working > 0) Text(pluralStringResource(R.plurals.status_working, working, working), color = ink.dim, fontSize = 12.sp)
            }
        }
    }
}

@Composable
private fun Section(title: String) {
    Text(
        title.uppercase(), color = Palette.dim, fontSize = 12.sp, fontWeight = FontWeight.SemiBold,
        letterSpacing = 1.sp, modifier = Modifier.padding(start = 4.dp, top = 8.dp).semantics { heading() },
    )
}

@Composable
private fun Banner(text: String) {
    Text(
        text, color = Palette.text, fontSize = 14.sp, lineHeight = 20.sp,
        modifier = Modifier.fillMaxWidth().clip(Palette.skin.cardShape).background(Palette.warn.copy(alpha = 0.12f)).padding(14.dp),
    )
}

private fun linkColor(link: Link) = when (link) {
    Link.Online -> Palette.good
    Link.Offline, Link.Rejected, Link.Outdated -> Palette.bad
    Link.Connecting -> Palette.warn
}

@Composable
private fun linkText(link: Link, name: String) = when (link) {
    Link.Online -> stringResource(R.string.link_online)
    Link.Offline -> stringResource(R.string.link_offline)
    Link.Rejected -> stringResource(R.string.link_rejected)
    Link.Outdated -> stringResource(R.string.link_outdated)
    Link.Connecting -> stringResource(R.string.looking_for, name)
}

// ---------------------------------------------------------------- one session

@Composable
internal fun SessionScreen(computerId: String, session: Session, now: Long, pr: PullRequest?, showBack: Boolean, onBack: () -> Unit) {
    val scope = rememberCoroutineScope()
    val context = LocalContext.current
    LazyColumn(Modifier.fillMaxSize(), contentPadding = PaddingValues(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        item {
            Row(verticalAlignment = Alignment.CenterVertically) {
                if (showBack) IconButton(onClick = onBack) {
                    Icon(Icons.AutoMirrored.Filled.ArrowBack, stringResource(R.string.back), tint = Palette.text)
                }
                Column(Modifier.weight(1f).semantics(mergeDescendants = true) {}) {
                    Text(
                        session.project.ifEmpty { session.agentName }, fontSize = 22.sp, fontWeight = FontWeight.Bold, fontFamily = Palette.head, color = Palette.text,
                        modifier = Modifier.semantics { heading() },
                    )
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Dot(Palette.status(session.status))
                        Spacer(Modifier.width(6.dp))
                        Text(session.activity, color = Palette.dim, fontSize = 13.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
                    }
                }
            }
        }
        item {
            Row(Modifier.horizontalScroll(rememberScrollState()), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Tag(session.agentName, Palette.parse(session.agentColor))
                if (session.model.isNotBlank()) Tag(session.model, Palette.dim)
                if (session.tools > 0) Tag(pluralStringResource(R.plurals.tools, session.tools, session.tools), Palette.dim)
                Tag("+${session.added} −${session.removed}", Palette.good)
                if (session.cost > 0) Tag("$" + "%.2f".format(session.cost), Palette.dim)
                if (session.worktree.isNotBlank()) Tag(session.worktree, Palette.info)
                Tag(ago(session.startedAt, now), Palette.dim)
            }
        }
        if (session.cwd.isNotBlank()) item {
            Text(session.cwd, color = Palette.faint, fontFamily = Palette.mono, fontSize = 12.sp, style = TextStyle(textDirection = TextDirection.Ltr))
        }
        if (session.name.isNotBlank()) item { Text(session.name, color = Palette.text, fontSize = 16.sp, fontWeight = FontWeight.SemiBold) }
        if (session.context >= 0) item(key = "context") { ContextGauge(session.context) }
        if (session.tasks.isNotEmpty()) item(key = "tasks") { TasksCard(session.tasks) }
        if (session.subagents.isNotEmpty()) item(key = "subagents") { SubagentsCard(session.subagents, now) }
        if (pr != null) item(key = "pr") { PullRequestCard(pr) }
        // A cloud session (claude.ai/code and the like) opens in the browser.
        if (session.url.startsWith("https://")) item {
            OutlinedButton(shape = Palette.button, onClick = { runCatching { context.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(session.url))) } }) {
                Text(stringResource(R.string.open_in_browser))
            }
        }
        if (session.prompt.isNotBlank()) item { Block(stringResource(R.string.you_asked), session.prompt, Palette.accent, markdown = false) }
        if (session.lastMessage.isNotBlank()) item { Block(stringResource(R.string.answer), session.lastMessage, Palette.good, markdown = true, key = "session:" + session.id) }
        if (session.canTell) item(key = "tell") { Tell(computerId, session) }
        if (session.diffs.isNotEmpty()) {
            item { Section(stringResource(R.string.files_changed)) }
            items(session.diffs, key = { "d" + it.at + it.path }) { DiffCard(it) }
        }
        if (session.steps.isNotEmpty()) {
            item { Section(stringResource(R.string.steps)) }
            items(session.steps, key = { "t" + it.at + it.text }) { step ->
                Row(Modifier.padding(horizontal = 4.dp).semantics(mergeDescendants = true) {}, verticalAlignment = Alignment.Top) {
                    Box(Modifier.padding(top = 6.dp)) {
                        Dot(
                            when (step.kind) {
                                "fail" -> Palette.bad
                                "done" -> Palette.good
                                "prompt" -> Palette.accent
                                else -> Palette.info
                            }, 7.dp,
                        )
                    }
                    Spacer(Modifier.width(10.dp))
                    Text(step.text, color = Palette.text, fontSize = 14.sp, modifier = Modifier.weight(1f))
                    Spacer(Modifier.width(8.dp))
                    Text(ago(step.at, now), color = Palette.faint, fontSize = 11.sp)
                }
            }
        }
        if (session.project.isNotBlank()) item(key = "mute") {
            val muted by Prefs.muted.collectAsStateWithLifecycle()
            SwitchRow(
                stringResource(R.string.mute_project), stringResource(R.string.mute_project_about, session.project),
                session.project in muted,
            ) { Prefs.setMuted(session.project, it) }
        }
        if (session.status == "done" || session.status == "idle" || session.status == "error") item {
            TextButton(onClick = { scope.launch { if (Nilo.dismiss(computerId, session.id)) onBack() } }) {
                Text(stringResource(R.string.dismiss), color = Palette.dim)
            }
        }
    }
}

/** Write to the session: Claude reads it now, or when it finishes what it is doing. */
@Composable
private fun Tell(computerId: String, session: Session) {
    val scope = rememberCoroutineScope()
    var text by rememberSaveable(session.id) { mutableStateOf("") }
    var busy by remember { mutableStateOf(false) }
    var outcome by remember(session.id) { mutableStateOf<Int?>(null) }
    LookCard() {
        Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            for (q in session.queued) Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    stringResource(R.string.tell_waiting, q), color = Palette.dim, fontSize = 13.sp, maxLines = 2, overflow = TextOverflow.Ellipsis,
                    modifier = Modifier.weight(1f),
                )
                // Not read yet: it can still be taken back.
                TextButton(onClick = { scope.launch { Nilo.ask(computerId, "unqueue", JSONObject().put("session", session.id).put("text", q)) } }) {
                    Text(stringResource(R.string.remove), color = Palette.dim)
                }
            }
            OutlinedTextField(
                value = text, onValueChange = { text = it; outcome = null }, minLines = 1, maxLines = 6,
                placeholder = { Text(stringResource(if (session.status == "working") R.string.tell_working else R.string.reply_hint)) },
                modifier = Modifier.fillMaxWidth(), trailingIcon = { MicButton { text = text.plusSaid(it); outcome = null } },
            )
            QuickReplies(text) { text = it; outcome = null }
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    outcome?.let { stringResource(it) }.orEmpty(), fontSize = 13.sp, modifier = Modifier.weight(1f),
                    color = if (outcome == R.string.tell_failed) Palette.bad else Palette.dim,
                )
                Button(shape = Palette.button, enabled = !busy && text.isNotBlank(), onClick = {
                    busy = true
                    scope.launch {
                        val how = Nilo.tell(computerId, session.id, text.trim())
                        outcome = when (how) {
                            null -> R.string.tell_failed
                            "sent" -> R.string.tell_sent
                            "queued" -> R.string.tell_queued
                            else -> R.string.tell_resumed
                        }
                        if (how != null) text = ""
                        busy = false
                    }
                }) { Text(stringResource(R.string.send_answer), fontWeight = FontWeight.Bold) }
            }
        }
    }
}

@Composable
private fun Block(title: String, text: String, tint: Color, markdown: Boolean, key: String? = null) {
    var open by remember { mutableStateOf(false) }
    LookCard() {
        Column(Modifier.fillMaxWidth().clickable { open = !open }.padding(14.dp)) {
            Text(title, color = tint, fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
            Spacer(Modifier.height(6.dp))
            if (markdown) MarkdownText(text, maxBlocks = if (open) Int.MAX_VALUE else 6)
            else Text(
                text, color = Palette.text, fontSize = 14.sp, lineHeight = 20.sp,
                maxLines = if (open) Int.MAX_VALUE else 8, overflow = TextOverflow.Ellipsis,
            )
            if (key != null) Row {
                ReadButton(key, text)
                CopyButton(text)
            }
        }
    }
}

@Composable
private fun DiffCard(diff: FileDiff) {
    var open by remember { mutableStateOf(false) }
    LookCard() {
        Column(Modifier.fillMaxWidth()) {
            Row(Modifier.fillMaxWidth().clickable { open = !open }.padding(14.dp), verticalAlignment = Alignment.CenterVertically) {
                Text(diff.file, color = Palette.text, fontSize = 14.sp, fontFamily = Palette.mono, modifier = Modifier.weight(1f), maxLines = 1, overflow = TextOverflow.Ellipsis)
                Text("+${diff.added}", color = Palette.good, fontSize = 12.sp, fontFamily = Palette.mono)
                Spacer(Modifier.width(6.dp))
                Text("−${diff.removed}", color = Palette.bad, fontSize = 12.sp, fontFamily = Palette.mono)
            }
            if (open) Column(
                Modifier.fillMaxWidth().background(Palette.night).horizontalScroll(rememberScrollState()).padding(10.dp)
            ) {
                for (line in diff.lines) {
                    val (color, bg) = when (line.type) {
                        "+" -> Palette.good to Palette.good.copy(alpha = 0.10f)
                        "-" -> Palette.bad to Palette.bad.copy(alpha = 0.10f)
                        else -> Palette.dim to Color.Transparent
                    }
                    Text(
                        "${line.type.ifBlank { " " }} ${line.text}", color = color, fontFamily = Palette.mono,
                        fontSize = 12.sp, softWrap = false, modifier = Modifier.background(bg),
                    )
                }
                if (diff.cut > 0) Text(
                    pluralStringResource(R.plurals.more_lines, diff.cut, diff.cut),
                    color = Palette.faint, fontSize = 12.sp,
                )
            }
        }
    }
}

// ---------------------------------------------------------------- history

@Composable
private fun HistoryScreen(onBack: () -> Unit) {
    val entries by History.entries.collectAsStateWithLifecycle()
    var confirmClear by remember { mutableStateOf(false) }
    var words by rememberSaveable { mutableStateOf("") }
    var kind by rememberSaveable { mutableStateOf(0) }
    val shown = remember(entries, words, kind) {
        entries.filter { e ->
            (kind == 0 || e.kind == (if (kind == 1) "session" else "answer")) &&
                words.split(" ").all { w -> listOf(e.project, e.computer, e.title, e.detail).any { it.contains(w, ignoreCase = true) } }
        }
    }
    val now = System.currentTimeMillis()
    LazyColumn(Modifier.fillMaxSize(), contentPadding = PaddingValues(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
        item {
            LookHeader { ink, dim ->
                IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, stringResource(R.string.back), tint = ink) }
                Text(
                    stringResource(R.string.history), fontSize = 22.sp, fontWeight = FontWeight.Bold, fontFamily = Palette.head, color = ink,
                    modifier = Modifier.weight(1f).semantics { heading() },
                )
                if (entries.isNotEmpty()) TextButton(onClick = { confirmClear = true }) { Text(stringResource(R.string.clear), color = dim) }
            }
        }
        if (entries.isEmpty()) item {
            Text(stringResource(R.string.history_empty), color = Palette.dim, fontSize = 14.sp, modifier = Modifier.padding(4.dp))
        }
        if (entries.size > 5) item(key = "find") {
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                OutlinedTextField(words, { words = it }, Modifier.fillMaxWidth(), singleLine = true, label = { Text(stringResource(R.string.find)) })
                Choices(listOf(stringResource(R.string.filter_all), stringResource(R.string.sessions), stringResource(R.string.answers)), kind) { kind = it }
            }
        }
        if (entries.isNotEmpty() && shown.isEmpty()) item { Text(stringResource(R.string.none_found), color = Palette.dim, fontSize = 14.sp, modifier = Modifier.padding(4.dp)) }
        items(shown, key = { "h" + it.at + it.kind + it.title.hashCode() }) { e ->
            val (label, tone) = outcome(e.outcome)
            LookCard() {
                Column(Modifier.fillMaxWidth().padding(14.dp).semantics(mergeDescendants = true) {}, verticalArrangement = Arrangement.spacedBy(4.dp)) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Tag(label, tone)
                        Spacer(Modifier.width(8.dp))
                        Text(
                            listOf(e.project, e.computer).filter { it.isNotBlank() }.joinToString(" · "),
                            color = Palette.dim, fontSize = 12.sp, modifier = Modifier.weight(1f), maxLines = 1, overflow = TextOverflow.Ellipsis,
                        )
                        Text(ago(e.at, now), color = Palette.faint, fontSize = 11.sp)
                    }
                    if (e.title.isNotBlank()) Text(e.title, color = Palette.text, fontSize = 14.sp, fontWeight = FontWeight.Medium, maxLines = 2, overflow = TextOverflow.Ellipsis)
                    if (e.detail.isNotBlank()) Text(
                        io.github.mobenlamine.nilo.companion.Markdown.plain(e.detail), color = Palette.dim, fontSize = 13.sp,
                        maxLines = 3, overflow = TextOverflow.Ellipsis,
                    )
                    if (e.added + e.removed > 0) Row {
                        Text("+${e.added}", color = Palette.good, fontSize = 12.sp, fontFamily = Palette.mono)
                        Spacer(Modifier.width(4.dp))
                        Text("−${e.removed}", color = Palette.bad, fontSize = 12.sp, fontFamily = Palette.mono)
                    }
                }
            }
        }
    }
    if (confirmClear) AlertDialog(
        onDismissRequest = { confirmClear = false },
        title = { Text(stringResource(R.string.clear_history)) },
        confirmButton = { TextButton(onClick = { History.clear(); confirmClear = false }) { Text(stringResource(R.string.clear), color = Palette.bad) } },
        dismissButton = { TextButton(onClick = { confirmClear = false }) { Text(stringResource(R.string.cancel)) } },
    )
}

@Composable
private fun outcome(o: String): Pair<String, Color> = when (o) {
    "allow" -> stringResource(R.string.allow) to Palette.good
    "always" -> stringResource(R.string.always) to Palette.good
    "allowEdited" -> stringResource(R.string.allow_edited) to Palette.good
    "deny" -> stringResource(R.string.deny) to Palette.bad
    "keepPlanning" -> stringResource(R.string.keep_planning) to Palette.warn
    "answer" -> stringResource(R.string.answer) to Palette.info
    "terminal" -> stringResource(R.string.in_terminal) to Palette.dim
    "done" -> stringResource(R.string.finished) to Palette.good
    "error" -> stringResource(R.string.failed) to Palette.bad
    else -> o to Palette.dim
}

// ---------------------------------------------------------------- settings

@Composable
private fun SettingsScreen(computers: List<Computer>, onAdd: () -> Unit, onBack: () -> Unit) {
    val context = LocalContext.current
    var background by remember { mutableStateOf(CompanionService.wanted(context)) }
    var confirmUnpair by remember { mutableStateOf<Computer?>(null) }
    val power = context.getSystemService(PowerManager::class.java)
    var unrestricted by remember { mutableStateOf(power.isIgnoringBatteryOptimizations(context.packageName)) }
    val biometric by Prefs.biometric.collectAsStateWithLifecycle()
    val theme by Prefs.theme.collectAsStateWithLifecycle()
    val dynamic by Prefs.dynamicColor.collectAsStateWithLifecycle()
    val haptics by Prefs.haptics.collectAsStateWithLifecycle()
    val usageAlerts by Prefs.usageAlerts.collectAsStateWithLifecycle()
    val finishedAlerts by Prefs.finishedAlerts.collectAsStateWithLifecycle()
    val onlyAway by Prefs.onlyAway.collectAsStateWithLifecycle()
    val quiet by Prefs.quiet.collectAsStateWithLifecycle()
    val muted by Prefs.muted.collectAsStateWithLifecycle()
    val live by Prefs.live.collectAsStateWithLifecycle()

    Column(Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        LookHeader { ink, _ ->
            IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, stringResource(R.string.back), tint = ink) }
            Text(stringResource(R.string.settings), fontSize = 22.sp, fontWeight = FontWeight.Bold, fontFamily = Palette.head, color = ink, modifier = Modifier.semantics { heading() })
        }

        Section(stringResource(R.string.computers))
        SettingCard {
            for ((i, c) in computers.withIndex()) key(c.id) {
                if (i > 0) HorizontalDivider(color = Palette.line)
                val p by c.pairing.collectAsStateWithLifecycle()
                val l by c.link.collectAsStateWithLifecycle()
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Column(Modifier.weight(1f).semantics(mergeDescendants = true) {}) {
                        Text(c.name, color = Palette.text, fontSize = 16.sp, fontWeight = FontWeight.SemiBold)
                        Text(
                            listOfNotNull(p.host ?: p.hosts.firstOrNull()).joinToString() + " · " + stringResource(R.string.port, p.port),
                            color = Palette.dim, fontSize = 13.sp, fontFamily = Palette.mono,
                        )
                        Row(verticalAlignment = Alignment.CenterVertically) {
                            Dot(linkColor(l))
                            Spacer(Modifier.width(6.dp))
                            Text(linkText(l, c.name), color = Palette.dim, fontSize = 13.sp)
                        }
                    }
                    TextButton(onClick = { confirmUnpair = c }) { Text(stringResource(R.string.unpair), color = Palette.bad) }
                }
            }
            HorizontalDivider(color = Palette.line)
            TextButton(onClick = onAdd) {
                Icon(Icons.Default.Add, null)
                Spacer(Modifier.width(6.dp))
                Text(stringResource(R.string.add_computer))
            }
        }

        Section(stringResource(R.string.notifications))
        SettingCard {
            SwitchRow(stringResource(R.string.background_title), stringResource(R.string.background_about), background) {
                background = it
                CompanionService.setWanted(context, it)
            }
            if (background && !unrestricted) {
                Text(stringResource(R.string.battery_about), color = Palette.dim, fontSize = 13.sp)
                OutlinedButton(shape = Palette.button, onClick = {
                    runCatching {
                        context.startActivity(
                            Intent(AndroidSettings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS) // Settings list, no special permission needed
                        )
                    }
                    unrestricted = power.isIgnoringBatteryOptimizations(context.packageName)
                }) { Text(stringResource(R.string.battery_button)) }
            }
            HorizontalDivider(color = Palette.line)
            SwitchRow(stringResource(R.string.finished_alerts), stringResource(R.string.finished_alerts_about), finishedAlerts, Prefs::setFinishedAlerts)
            HorizontalDivider(color = Palette.line)
            SwitchRow(stringResource(R.string.usage_alerts), stringResource(R.string.usage_alerts_about), usageAlerts, Prefs::setUsageAlerts)
            HorizontalDivider(color = Palette.line)
            SwitchRow(stringResource(R.string.only_away), stringResource(R.string.only_away_about), onlyAway, Prefs::setOnlyAway)
            HorizontalDivider(color = Palette.line)
            SwitchRow(stringResource(R.string.quiet), stringResource(R.string.quiet_about), quiet.on) { Prefs.setQuiet(quiet.copy(on = it)) }
            if (quiet.on) Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                TimeButton(stringResource(R.string.quiet_from, clock(context, quiet.from)), quiet.from) { Prefs.setQuiet(quiet.copy(from = it)) }
                TimeButton(stringResource(R.string.quiet_to, clock(context, quiet.to)), quiet.to) { Prefs.setQuiet(quiet.copy(to = it)) }
            }
            if (Notifier.hasLive) {
                HorizontalDivider(color = Palette.line)
                SwitchRow(stringResource(R.string.live), stringResource(R.string.live_about), live) {
                    Prefs.setLive(it)
                    Notifier.live(context)
                }
            }
            if (muted.isNotEmpty()) {
                HorizontalDivider(color = Palette.line)
                Text(stringResource(R.string.muted_projects), color = Palette.dim, fontSize = 13.sp)
                for (p in muted.sorted()) Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(p, color = Palette.text, fontSize = 15.sp, modifier = Modifier.weight(1f))
                    TextButton(onClick = { Prefs.setMuted(p, false) }) { Text(stringResource(R.string.unmute)) }
                }
            }
            HorizontalDivider(color = Palette.line)
            TextButton(onClick = {
                context.startActivity(Intent(AndroidSettings.ACTION_APP_NOTIFICATION_SETTINGS).putExtra(AndroidSettings.EXTRA_APP_PACKAGE, context.packageName))
            }) { Text(stringResource(R.string.notification_settings)) }
        }

        Section(stringResource(R.string.security))
        SettingCard {
            Text(stringResource(R.string.biometric_about), color = Palette.dim, fontSize = 13.sp)
            Choice(stringResource(R.string.biometric_off), biometric == Prefs.Biometric.Off) { Prefs.setBiometric(Prefs.Biometric.Off) }
            Choice(stringResource(R.string.biometric_risky), biometric == Prefs.Biometric.Risky) { Prefs.setBiometric(Prefs.Biometric.Risky) }
            Choice(stringResource(R.string.biometric_always), biometric == Prefs.Biometric.Always) { Prefs.setBiometric(Prefs.Biometric.Always) }
        }

        Section(stringResource(R.string.appearance))
        SettingCard {
            Text(stringResource(R.string.theme), color = Palette.text, fontSize = 15.sp)
            LookGallery()
            HorizontalDivider(color = Palette.line)
            Choice(stringResource(R.string.theme_system), theme == Prefs.Theme.System) { Prefs.setTheme(Prefs.Theme.System) }
            Choice(stringResource(R.string.theme_light), theme == Prefs.Theme.Light) { Prefs.setTheme(Prefs.Theme.Light) }
            Choice(stringResource(R.string.theme_dark), theme == Prefs.Theme.Dark) { Prefs.setTheme(Prefs.Theme.Dark) }
            if (Build.VERSION.SDK_INT >= 31) {
                HorizontalDivider(color = Palette.line)
                SwitchRow(stringResource(R.string.dynamic_color), stringResource(R.string.dynamic_color_about), dynamic, Prefs::setDynamicColor)
            }
            HorizontalDivider(color = Palette.line)
            SwitchRow(stringResource(R.string.haptics), stringResource(R.string.haptics_about), haptics, Prefs::setHaptics)
        }

        Text(
            stringResource(R.string.version, BuildConfig.VERSION_NAME), color = Palette.faint, fontSize = 12.sp,
            modifier = Modifier.fillMaxWidth(), textAlign = TextAlign.Center,
        )
    }

    confirmUnpair?.let { c ->
        AlertDialog(
            onDismissRequest = { confirmUnpair = null },
            title = { Text(stringResource(R.string.unpair_title)) },
            text = { Text(stringResource(R.string.unpair_confirm, c.name)) },
            confirmButton = {
                TextButton(onClick = {
                    confirmUnpair = null
                    Nilo.unpair(c.id)
                    if (Nilo.computers.value.isEmpty()) {
                        CompanionService.stop(context)
                        onBack()
                    }
                }) { Text(stringResource(R.string.unpair), color = Palette.bad) }
            },
            dismissButton = { TextButton(onClick = { confirmUnpair = null }) { Text(stringResource(R.string.cancel)) } },
        )
    }
}

/** Every theme in small; a tap wears it at once. The computer's own comes first. */
@Composable
private fun LookGallery() {
    val worn by Prefs.look.collectAsStateWithLifecycle()
    val computers by Prefs.computerLook.collectAsStateWithLifecycle()
    val dark = isDark()
    val language = LocalConfiguration.current.locales[0].language
    val choices: List<Pair<String, Look>> = remember(computers) { listOf(Prefs.LIKE_COMPUTER to computers) + Looks.all.map { it.id to it } }
    val list = rememberLazyListState(choices.indexOfFirst { it.first == worn }.coerceAtLeast(0))
    LazyRow(state = list, horizontalArrangement = Arrangement.spacedBy(10.dp), modifier = Modifier.selectableGroup()) {
        items(choices, key = { it.first }) { (id, look) ->
            val on = id == worn
            val skin = remember(look, dark, language) { look.side(dark).let { Skin(it, fonts = fontsOf(it, language)) } }
            Column(
                Modifier.width(120.dp).clip(Palette.skin.inner(16))
                    .background(if (on) Palette.accent.copy(alpha = 0.14f) else Color.Transparent)
                    .selectable(selected = on, role = Role.RadioButton) { Prefs.setLook(id) }.padding(6.dp),
                horizontalAlignment = Alignment.CenterHorizontally,
            ) {
                LookMini(
                    skin, Modifier.fillMaxWidth().height(190.dp).clip(RoundedCornerShape(12.dp))
                        .border(if (on) 2.dp else 1.dp, if (on) Palette.accent else Palette.line, RoundedCornerShape(12.dp)),
                )
                Text(
                    stringResource(lookName(id)), color = Palette.text, fontSize = 13.sp, lineHeight = 16.sp, textAlign = TextAlign.Center,
                    minLines = 2, maxLines = 2, fontWeight = if (on) FontWeight.Bold else FontWeight.Normal, modifier = Modifier.padding(top = 6.dp),
                )
            }
        }
    }
}

private fun lookName(id: String): Int = when (id) {
    Prefs.LIKE_COMPUTER -> R.string.look_computer
    "veilleuse" -> R.string.look_veilleuse
    "zellige" -> R.string.look_zellige
    "cartouche" -> R.string.look_cartouche
    "windows" -> R.string.look_windows
    "tahoe" -> R.string.look_tahoe
    "depenses" -> R.string.look_depenses
    "ligne" -> R.string.look_ligne
    "synthe" -> R.string.look_synthe
    "orbite" -> R.string.look_orbite
    else -> R.string.look_classic
}

/** A time of today, or a day and a time. */
private fun moment(context: Context, at: Long): String =
    if (android.text.format.DateUtils.isToday(at)) DateFormat.getTimeFormat(context).format(at)
    else android.text.format.DateUtils.formatDateTime(
        context, at, android.text.format.DateUtils.FORMAT_SHOW_WEEKDAY or android.text.format.DateUtils.FORMAT_SHOW_TIME,
    )

/** "22:00", the way the phone writes a time. */
private fun clock(context: Context, minutes: Int): String {
    val at = java.util.Calendar.getInstance().apply {
        set(java.util.Calendar.HOUR_OF_DAY, minutes / 60)
        set(java.util.Calendar.MINUTE, minutes % 60)
    }
    return DateFormat.getTimeFormat(context).format(at.time)
}

@Composable
private fun TimeButton(label: String, minutes: Int, onPick: (Int) -> Unit) {
    val context = LocalContext.current
    OutlinedButton(shape = Palette.button, onClick = {
        TimePickerDialog(context, { _, h, m -> onPick(h * 60 + m) }, minutes / 60, minutes % 60, DateFormat.is24HourFormat(context)).show()
    }) { Text(label) }
}

@Composable
internal fun SwitchRow(title: String, about: String, checked: Boolean, onChange: (Boolean) -> Unit) {
    Row(
        Modifier.fillMaxWidth().selectable(selected = checked, role = Role.Switch) { onChange(!checked) },
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(Modifier.weight(1f)) {
            Text(title, color = Palette.text, fontSize = 15.sp)
            Text(about, color = Palette.dim, fontSize = 13.sp)
        }
        Spacer(Modifier.width(8.dp))
        Switch(checked = checked, onCheckedChange = null)
    }
}

@Composable
private fun Choice(label: String, selected: Boolean, onClick: () -> Unit) {
    Row(
        Modifier.fillMaxWidth().clip(Palette.skin.inner(10)).selectable(selected = selected, role = Role.RadioButton, onClick = onClick)
            .padding(vertical = 4.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        RadioButton(selected = selected, onClick = null)
        Spacer(Modifier.width(10.dp))
        Text(label, color = Palette.text, fontSize = 15.sp)
    }
}

@Composable
private fun SettingCard(content: @Composable () -> Unit) {
    LookCard() {
        Column(Modifier.fillMaxWidth().padding(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) { content() }
    }
}
