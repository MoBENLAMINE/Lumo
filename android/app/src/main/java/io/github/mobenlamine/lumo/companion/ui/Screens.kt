package io.github.mobenlamine.lumo.companion.ui

import android.content.Intent
import android.net.Uri
import android.os.PowerManager
import android.provider.Settings as AndroidSettings
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material.icons.filled.Refresh
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import io.github.mobenlamine.lumo.companion.BuildConfig
import io.github.mobenlamine.lumo.companion.CompanionService
import io.github.mobenlamine.lumo.companion.FileDiff
import io.github.mobenlamine.lumo.companion.Link
import io.github.mobenlamine.lumo.companion.Lumo
import io.github.mobenlamine.lumo.companion.LumoState
import io.github.mobenlamine.lumo.companion.R
import io.github.mobenlamine.lumo.companion.Session
import kotlinx.coroutines.launch

/** What the pairing screen needs from the activity. */
class PairActions(
    val scan: () -> Unit,
    val pairLink: (String) -> Unit,
    val busy: Boolean,
    val error: String?,
)

@Composable
fun LumoScreen(pair: PairActions) {
    val pairing by Lumo.pairing.collectAsStateWithLifecycle()
    val state by Lumo.state.collectAsStateWithLifecycle()
    val link by Lumo.link.collectAsStateWithLifecycle()
    var openSession by rememberSaveable { mutableStateOf<String?>(null) }
    var settings by rememberSaveable { mutableStateOf(false) }

    Surface(Modifier.fillMaxSize(), color = Palette.night) {
        Box(Modifier.safeDrawingPadding()) {
            val session = state?.sessions?.firstOrNull { it.id == openSession }
            when {
                pairing == null -> PairScreen(pair)
                settings -> {
                    BackHandler { settings = false }
                    SettingsScreen(link) { settings = false }
                }
                session != null -> {
                    BackHandler { openSession = null }
                    SessionScreen(session, state!!.now) { openSession = null }
                }
                else -> HomeScreen(state, link, pairing!!.name, onSession = { openSession = it }, onSettings = { settings = true })
            }
        }
    }
}

// ---------------------------------------------------------------- pairing

@Composable
private fun PairScreen(pair: PairActions) {
    var paste by remember { mutableStateOf("") }
    var showPaste by remember { mutableStateOf(false) }
    Column(
        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.spacedBy(16.dp),
    ) {
        Spacer(Modifier.height(24.dp))
        Mascot("idle", 180.dp)
        Text(
            stringResource(R.string.pair_title), fontSize = 26.sp, fontWeight = FontWeight.Bold,
            color = Palette.text, textAlign = TextAlign.Center,
        )
        Text(stringResource(R.string.pair_subtitle), color = Palette.dim, fontSize = 15.sp, textAlign = TextAlign.Center)
        Card(colors = CardDefaults.cardColors(containerColor = Palette.card), shape = RoundedCornerShape(18.dp)) {
            Column(Modifier.padding(18.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
                for ((i, step) in listOf(R.string.pair_step1, R.string.pair_step2, R.string.pair_step3).withIndex()) {
                    Row(verticalAlignment = Alignment.Top) {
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
            Button(onClick = pair.scan, modifier = Modifier.fillMaxWidth().height(52.dp)) {
                Text(stringResource(R.string.scan_code), fontSize = 16.sp, fontWeight = FontWeight.Bold)
            }
            TextButton(onClick = { showPaste = !showPaste }) { Text(stringResource(R.string.paste_link), color = Palette.dim) }
            if (showPaste) {
                OutlinedTextField(
                    value = paste, onValueChange = { paste = it }, modifier = Modifier.fillMaxWidth(),
                    placeholder = { Text("lumo://pair?…") }, singleLine = true,
                )
                OutlinedButton(onClick = { pair.pairLink(paste) }, enabled = paste.isNotBlank()) { Text(stringResource(R.string.pair)) }
            }
        }
        pair.error?.let { Text(it, color = Palette.bad, textAlign = TextAlign.Center, fontSize = 14.sp) }
    }
}

// ---------------------------------------------------------------- home

@Composable
private fun HomeScreen(state: LumoState?, link: Link, name: String, onSession: (String) -> Unit, onSettings: () -> Unit) {
    LazyColumn(
        Modifier.fillMaxSize(),
        contentPadding = PaddingValues(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        item {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Column(Modifier.weight(1f)) {
                    Text(state?.name?.ifEmpty { null } ?: name, fontSize = 22.sp, fontWeight = FontWeight.Bold, color = Palette.text)
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Dot(linkColor(link))
                        Spacer(Modifier.width(6.dp))
                        Text(linkText(link, name), color = Palette.dim, fontSize = 13.sp)
                    }
                }
                if (link == Link.Offline || link == Link.Rejected) IconButton(onClick = { Lumo.retry() }) {
                    Icon(Icons.Default.Refresh, stringResource(R.string.retry), tint = Palette.dim)
                }
                IconButton(onClick = onSettings) { Icon(Icons.Default.Settings, stringResource(R.string.settings), tint = Palette.dim) }
            }
        }
        item { Hero(state, link) }
        if (link == Link.Rejected) item { Banner(stringResource(R.string.rejected_help)) }
        else if (link == Link.Offline && state == null) item { Banner(stringResource(R.string.offline_help)) }

        val requests = state?.requests.orEmpty()
        if (requests.isNotEmpty()) {
            item { Section(stringResource(R.string.needs_you)) }
            items(requests, key = { "r" + it.id }) { RequestCard(it) }
        }
        val sessions = state?.sessions.orEmpty()
        if (state != null) item { Section(stringResource(R.string.sessions)) }
        if (state != null && sessions.isEmpty()) item {
            Text(stringResource(R.string.no_sessions), color = Palette.dim, fontSize = 14.sp, modifier = Modifier.padding(4.dp))
        }
        items(sessions, key = { "s" + it.id }) { s -> SessionRow(s, state!!.now) { onSession(s.id) } }
    }
}

@Composable
private fun Hero(state: LumoState?, link: Link) {
    Card(colors = CardDefaults.cardColors(containerColor = Palette.card), shape = RoundedCornerShape(22.dp)) {
        Column(Modifier.fillMaxWidth().padding(18.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Mascot(if (link == Link.Online) state?.mood ?: "idle" else "sad", 96.dp)
                Spacer(Modifier.width(12.dp))
                Column(Modifier.weight(1f)) {
                    val headline = when {
                        link != Link.Online && state == null -> stringResource(R.string.link_connecting)
                        state == null -> ""
                        state.headline.isNotBlank() -> state.headline
                        else -> stringResource(R.string.all_quiet)
                    }
                    Text(headline, color = Palette.text, fontSize = 18.sp, fontWeight = FontWeight.SemiBold, maxLines = 3, overflow = TextOverflow.Ellipsis)
                    if (!state?.headlineProject.isNullOrBlank())
                        Text(state!!.headlineProject, color = Palette.parse(state.headlineColor), fontSize = 13.sp)
                }
            }
            val usage = state?.usage
            if (usage != null && usage.has) {
                Spacer(Modifier.height(14.dp))
                HorizontalDivider(color = Palette.line)
                Spacer(Modifier.height(14.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(24.dp)) {
                    UsageRing(stringResource(R.string.five_hours), usage.fiveHour, usage.fiveHourReset, state!!.now)
                    UsageRing(stringResource(R.string.seven_days), usage.sevenDay, usage.sevenDayReset, state!!.now)
                }
            }
        }
    }
}

@Composable
private fun Section(title: String) {
    Text(
        title.uppercase(), color = Palette.dim, fontSize = 12.sp, fontWeight = FontWeight.SemiBold,
        letterSpacing = 1.sp, modifier = Modifier.padding(start = 4.dp, top = 8.dp),
    )
}

@Composable
private fun Banner(text: String) {
    Text(
        text, color = Palette.text, fontSize = 14.sp, lineHeight = 20.sp,
        modifier = Modifier.fillMaxWidth().clip(RoundedCornerShape(14.dp)).background(Palette.warn.copy(alpha = 0.12f)).padding(14.dp),
    )
}

private fun linkColor(link: Link) = when (link) {
    Link.Online -> Palette.good
    Link.Offline, Link.Rejected -> Palette.bad
    else -> Palette.warn
}

@Composable
private fun linkText(link: Link, name: String) = when (link) {
    Link.Online -> stringResource(R.string.link_online)
    Link.Offline -> stringResource(R.string.link_offline)
    Link.Rejected -> stringResource(R.string.link_rejected)
    else -> stringResource(R.string.looking_for, name)
}

// ---------------------------------------------------------------- one session

@Composable
private fun SessionScreen(session: Session, now: Long, onBack: () -> Unit) {
    val scope = androidx.compose.runtime.rememberCoroutineScope()
    LazyColumn(Modifier.fillMaxSize(), contentPadding = PaddingValues(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        item {
            Row(verticalAlignment = Alignment.CenterVertically) {
                IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, stringResource(R.string.back), tint = Palette.text) }
                Column(Modifier.weight(1f)) {
                    Text(session.project.ifEmpty { session.agentName }, fontSize = 22.sp, fontWeight = FontWeight.Bold, color = Palette.text)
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
                if (session.tools > 0) Tag(androidx.compose.ui.res.pluralStringResource(R.plurals.tools, session.tools, session.tools), Palette.dim)
                Tag("+${session.added} −${session.removed}", Palette.good)
                Tag(ago(session.startedAt, now), Palette.dim)
            }
        }
        if (session.cwd.isNotBlank()) item {
            Text(session.cwd, color = Palette.faint, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
        }
        if (session.prompt.isNotBlank()) item { Block(stringResource(R.string.you_asked), session.prompt, Palette.accent) }
        if (session.lastMessage.isNotBlank()) item { Block(stringResource(R.string.answer), session.lastMessage, Palette.good) }
        if (session.diffs.isNotEmpty()) {
            item { Section(stringResource(R.string.files_changed)) }
            items(session.diffs, key = { "d" + it.at + it.path }) { DiffCard(it) }
        }
        if (session.steps.isNotEmpty()) {
            item { Section(stringResource(R.string.steps)) }
            items(session.steps, key = { "t" + it.at + it.text }) { step ->
                Row(Modifier.padding(horizontal = 4.dp), verticalAlignment = Alignment.Top) {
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
        if (session.status == "done" || session.status == "idle" || session.status == "error") item {
            TextButton(onClick = { scope.launch { if (Lumo.dismiss(session.id)) onBack() } }) {
                Text(stringResource(R.string.dismiss), color = Palette.dim)
            }
        }
    }
}

@Composable
private fun Block(title: String, text: String, tint: androidx.compose.ui.graphics.Color) {
    var open by remember { mutableStateOf(false) }
    Card(colors = CardDefaults.cardColors(containerColor = Palette.card), shape = RoundedCornerShape(16.dp)) {
        Column(Modifier.fillMaxWidth().clickable { open = !open }.padding(14.dp)) {
            Text(title, color = tint, fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
            Spacer(Modifier.height(6.dp))
            Text(
                text, color = Palette.text, fontSize = 14.sp, lineHeight = 20.sp,
                maxLines = if (open) Int.MAX_VALUE else 8, overflow = TextOverflow.Ellipsis,
            )
        }
    }
}

@Composable
private fun DiffCard(diff: FileDiff) {
    var open by remember { mutableStateOf(false) }
    Card(colors = CardDefaults.cardColors(containerColor = Palette.card), shape = RoundedCornerShape(14.dp)) {
        Column(Modifier.fillMaxWidth()) {
            Row(Modifier.fillMaxWidth().clickable { open = !open }.padding(14.dp), verticalAlignment = Alignment.CenterVertically) {
                Text(diff.file, color = Palette.text, fontSize = 14.sp, fontFamily = FontFamily.Monospace, modifier = Modifier.weight(1f), maxLines = 1, overflow = TextOverflow.Ellipsis)
                Text("+${diff.added}", color = Palette.good, fontSize = 12.sp, fontFamily = FontFamily.Monospace)
                Spacer(Modifier.width(6.dp))
                Text("−${diff.removed}", color = Palette.bad, fontSize = 12.sp, fontFamily = FontFamily.Monospace)
            }
            if (open) Column(
                Modifier.fillMaxWidth().background(Palette.night).horizontalScroll(rememberScrollState()).padding(10.dp)
            ) {
                for (line in diff.lines) {
                    val (color, bg) = when (line.type) {
                        "+" -> Palette.good to Palette.good.copy(alpha = 0.08f)
                        "-" -> Palette.bad to Palette.bad.copy(alpha = 0.08f)
                        else -> Palette.dim to androidx.compose.ui.graphics.Color.Transparent
                    }
                    Text(
                        "${line.type.ifBlank { " " }} ${line.text}", color = color, fontFamily = FontFamily.Monospace,
                        fontSize = 12.sp, softWrap = false, modifier = Modifier.background(bg),
                    )
                }
                if (diff.cut > 0) Text(
                    androidx.compose.ui.res.pluralStringResource(R.plurals.more_lines, diff.cut, diff.cut),
                    color = Palette.faint, fontSize = 12.sp,
                )
            }
        }
    }
}

// ---------------------------------------------------------------- settings

@Composable
private fun SettingsScreen(link: Link, onBack: () -> Unit) {
    val context = LocalContext.current
    val pairing by Lumo.pairing.collectAsStateWithLifecycle()
    var background by remember { mutableStateOf(CompanionService.wanted(context)) }
    var confirmUnpair by remember { mutableStateOf(false) }
    val power = context.getSystemService(PowerManager::class.java)
    var unrestricted by remember { mutableStateOf(power.isIgnoringBatteryOptimizations(context.packageName)) }

    Column(Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, stringResource(R.string.back), tint = Palette.text) }
            Text(stringResource(R.string.settings), fontSize = 22.sp, fontWeight = FontWeight.Bold, color = Palette.text)
        }

        Section(stringResource(R.string.computer))
        SettingCard {
            Text(pairing?.name.orEmpty(), color = Palette.text, fontSize = 16.sp, fontWeight = FontWeight.SemiBold)
            Text(
                listOfNotNull(pairing?.host ?: pairing?.hosts?.firstOrNull()).joinToString() + " · " + stringResource(R.string.port, pairing?.port ?: 0),
                color = Palette.dim, fontSize = 13.sp, fontFamily = FontFamily.Monospace,
            )
            Row(verticalAlignment = Alignment.CenterVertically) {
                Dot(linkColor(link))
                Spacer(Modifier.width(6.dp))
                Text(linkText(link, pairing?.name.orEmpty()), color = Palette.dim, fontSize = 13.sp)
            }
        }

        Section(stringResource(R.string.notifications))
        SettingCard {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Column(Modifier.weight(1f)) {
                    Text(stringResource(R.string.background_title), color = Palette.text, fontSize = 15.sp)
                    Text(stringResource(R.string.background_about), color = Palette.dim, fontSize = 13.sp)
                }
                Switch(checked = background, onCheckedChange = {
                    background = it
                    CompanionService.setWanted(context, it)
                })
            }
            if (background && !unrestricted) {
                HorizontalDivider(color = Palette.line)
                Text(stringResource(R.string.battery_about), color = Palette.dim, fontSize = 13.sp)
                OutlinedButton(onClick = {
                    runCatching {
                        context.startActivity(
                            Intent(AndroidSettings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS, Uri.parse("package:${context.packageName}"))
                        )
                    }
                    unrestricted = power.isIgnoringBatteryOptimizations(context.packageName)
                }) { Text(stringResource(R.string.battery_button)) }
            }
            HorizontalDivider(color = Palette.line)
            TextButton(onClick = {
                context.startActivity(Intent(AndroidSettings.ACTION_APP_NOTIFICATION_SETTINGS).putExtra(AndroidSettings.EXTRA_APP_PACKAGE, context.packageName))
            }) { Text(stringResource(R.string.notification_settings)) }
        }

        Section(stringResource(R.string.pairing))
        SettingCard {
            Text(stringResource(R.string.unpair_about), color = Palette.dim, fontSize = 13.sp)
            OutlinedButton(onClick = { confirmUnpair = true }) { Text(stringResource(R.string.unpair), color = Palette.bad) }
        }

        Text(
            stringResource(R.string.version, BuildConfig.VERSION_NAME), color = Palette.faint, fontSize = 12.sp,
            modifier = Modifier.fillMaxWidth(), textAlign = TextAlign.Center,
        )
    }

    if (confirmUnpair) AlertDialog(
        onDismissRequest = { confirmUnpair = false },
        title = { Text(stringResource(R.string.unpair_title)) },
        text = { Text(stringResource(R.string.unpair_confirm, pairing?.name.orEmpty())) },
        confirmButton = {
            TextButton(onClick = {
                confirmUnpair = false
                CompanionService.stop(context)
                Lumo.unpair()
                onBack()
            }) { Text(stringResource(R.string.unpair), color = Palette.bad) }
        },
        dismissButton = { TextButton(onClick = { confirmUnpair = false }) { Text(stringResource(R.string.cancel)) } },
    )
}

@Composable
private fun SettingCard(content: @Composable () -> Unit) {
    Card(colors = CardDefaults.cardColors(containerColor = Palette.card), shape = RoundedCornerShape(16.dp)) {
        Column(Modifier.fillMaxWidth().padding(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) { content() }
    }
}
