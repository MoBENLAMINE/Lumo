package io.github.mobenlamine.nilo.companion.ui

import androidx.compose.ui.text.style.TextDirection
import android.widget.Toast
import androidx.compose.animation.animateContentSize
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Checkbox
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.RadioButton
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.SwipeToDismissBox
import androidx.compose.material3.SwipeToDismissBoxValue
import androidx.compose.material3.rememberSwipeToDismissBoxState
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import io.github.mobenlamine.nilo.companion.Nilo
import io.github.mobenlamine.nilo.companion.Prefs
import io.github.mobenlamine.nilo.companion.Risk
import io.github.mobenlamine.nilo.companion.R
import io.github.mobenlamine.nilo.companion.Request
import io.github.mobenlamine.nilo.companion.Session
import kotlinx.coroutines.launch
import org.json.JSONArray
import org.json.JSONObject

/** Asks for your fingerprint (or screen lock) before a risky Allow; true once you gave it. */
val LocalGuard = staticCompositionLocalOf<suspend (String) -> Boolean> { { true } }

/** A request waiting on you, with the island's answers. [computer] names its computer when there are several. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
fun RequestCard(computerId: String, request: Request, computer: String? = null) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val guard = LocalGuard.current
    val haptics = LocalHapticFeedback.current
    val hapticsOn by Prefs.haptics.collectAsStateWithLifecycle()
    var busy by remember(request.id) { mutableStateOf(false) }
    val failed = stringResource(R.string.answer_failed)

    fun send(action: String, extra: JSONObject.() -> Unit = {}) {
        if (busy) return
        busy = true
        if (hapticsOn) haptics.performHapticFeedback(HapticFeedbackType.LongPress)
        scope.launch {
            val allowing = action == "allow" || action == "always" || action == "allowEdited"
            // A command you changed is judged as you wrote it.
            val asked = if (action == "allowEdited") request.edited(JSONObject().apply(extra).optString("command")) else request
            if (allowing && Prefs.needsBiometric(asked) && !guard(request.title)) {
                busy = false
                return@launch
            }
            if (!Nilo.act(computerId, request.id, action, extra)) Toast.makeText(context, failed, Toast.LENGTH_LONG).show()
            busy = false
        }
    }
    val risky = request.kind == "permission" && Risk.isRisky(request)

    val ground = Palette.tone("waiting")
    val agentColor = Palette.parse(request.agentColor, ground = ground)
    // A permission can be answered with a swipe: right to allow, left to deny.
    Swipeable(request.kind == "permission", onAllow = { send("allow") }, onDeny = { send("deny") }) {
    LookCard(Modifier.fillMaxWidth(), status = "waiting", border = if (Palette.skin.console) Palette.text else Palette.warn.copy(alpha = 0.45f)) {
        Column(Modifier.padding(16.dp).animateContentSize(), verticalArrangement = Arrangement.spacedBy(10.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Dot(agentColor)
                Spacer(Modifier.width(8.dp))
                Text(
                    listOfNotNull(request.project.ifEmpty { stringResource(R.string.an_agent) }, computer).joinToString(" · "),
                    color = Palette.dim, fontSize = 13.sp,
                    modifier = Modifier.weight(1f), maxLines = 1, overflow = TextOverflow.Ellipsis,
                )
                if (risky) {
                    Tag(stringResource(R.string.risky), Palette.bad, ground)
                    Spacer(Modifier.width(6.dp))
                }
                Tag(
                    when (request.kind) {
                        "plan" -> stringResource(R.string.kind_plan)
                        "question" -> stringResource(R.string.kind_question)
                        "notice" -> stringResource(R.string.kind_notice)
                        else -> stringResource(R.string.kind_permission)
                    },
                    Palette.warn, ground,
                )
            }
            Text(request.title, fontSize = 18.sp, fontWeight = FontWeight.Bold, fontFamily = Palette.head, color = Palette.text)

            when (request.kind) {
                "question" -> Questions(request, busy) { answers -> send("answer") { put("answers", answers) } }
                "plan" -> Plan(request, busy, ::send)
                "notice" -> {
                    Detail(request.detail, mono = true)
                    Text(stringResource(R.string.notice_about), color = Palette.dim, fontSize = 13.sp)
                    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.End) {
                        TextButton(onClick = { send("terminal") }, enabled = !busy) { Text(stringResource(R.string.ok)) }
                    }
                }
                else -> {
                    Detail(request.detail, mono = true)
                    var noting by remember(request.id) { mutableStateOf(false) }
                    var note by remember(request.id) { mutableStateOf("") }
                    var command by remember(request.id) { mutableStateOf(request.command) }
                    var editing by remember(request.id) { mutableStateOf(false) }
                    if (editing) {
                        OutlinedTextField(
                            value = command, onValueChange = { command = it }, modifier = Modifier.fillMaxWidth(), minLines = 1, maxLines = 8,
                            textStyle = TextStyle(fontFamily = Palette.mono, fontSize = 13.sp, color = Palette.text),
                        )
                        if (Risk.isRisky(request.edited(command))) Text(stringResource(R.string.edited_risky), color = Palette.bad.on(ground), fontSize = 13.sp)
                        FlowRow(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp, Alignment.End)) {
                            TextButton(onClick = { editing = false; command = request.command }, enabled = !busy) { Text(stringResource(R.string.cancel), color = Palette.dim) }
                            Button(
                                shape = Palette.button,
                                onClick = { send("allowEdited") { put("command", command) } }, enabled = !busy && command.isNotBlank(),
                                colors = ButtonDefaults.buttonColors(containerColor = Palette.allow, contentColor = Palette.onAllow),
                            ) { Text(stringResource(R.string.allow_edited), fontWeight = FontWeight.Bold) }
                        }
                    } else if (noting) {
                        // Claude reads the note: "use the staging database instead".
                        OutlinedTextField(
                            value = note, onValueChange = { note = it },
                            placeholder = { Text(stringResource(R.string.deny_note_hint)) },
                            modifier = Modifier.fillMaxWidth(), minLines = 1, maxLines = 4,
                        )
                        FlowRow(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp, Alignment.End)) {
                            TextButton(onClick = { noting = false }, enabled = !busy) { Text(stringResource(R.string.cancel), color = Palette.dim) }
                            Button(
                                shape = Palette.button,
                                onClick = { send("deny") { put("reason", note) } }, enabled = !busy && note.isNotBlank(),
                                colors = ButtonDefaults.buttonColors(containerColor = Palette.bad, contentColor = Color.White.on(Palette.bad)),
                            ) { Text(stringResource(R.string.deny_send), fontWeight = FontWeight.Bold) }
                        }
                    } else FlowRow(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp, Alignment.End)) {
                        TextButton(onClick = { send("terminal") }, enabled = !busy) {
                            Text(stringResource(R.string.in_terminal), color = Palette.dim)
                        }
                        if (request.command.isNotEmpty()) TextButton(onClick = { editing = true }, enabled = !busy) {
                            Text(stringResource(R.string.edit_command), color = Palette.dim)
                        }
                        TextButton(onClick = { noting = true }, enabled = !busy) {
                            Text(stringResource(R.string.deny_note), color = Palette.bad.on(ground))
                        }
                        OutlinedButton(
                            shape = Palette.button,
                            onClick = { send("deny") }, enabled = !busy,
                            border = BorderStroke(1.dp, Palette.bad.copy(alpha = 0.6f)),
                            colors = ButtonDefaults.outlinedButtonColors(contentColor = Palette.bad.on(ground)),
                        ) { Text(stringResource(R.string.deny)) }
                        if (request.canAlways) OutlinedButton(
                            shape = Palette.button,
                            onClick = { send("always") }, enabled = !busy,
                            border = BorderStroke(1.dp, Palette.good.copy(alpha = 0.6f)),
                            colors = ButtonDefaults.outlinedButtonColors(contentColor = Palette.good.on(ground)),
                        ) { Text(stringResource(R.string.always)) }
                        Button(
                            shape = Palette.button,
                            onClick = { send("allow") }, enabled = !busy,
                            colors = ButtonDefaults.buttonColors(containerColor = Palette.allow, contentColor = Palette.onAllow),
                        ) { Text(stringResource(R.string.allow), fontWeight = FontWeight.Bold) }
                    }
                }
            }
        }
    }
    }
}

/** Swipe right to allow, left to deny; the card springs back and the answer goes out (guarded like a tap). */
@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun Swipeable(enabled: Boolean, onAllow: () -> Unit, onDeny: () -> Unit, content: @Composable () -> Unit) {
    if (!enabled) {
        content()
        return
    }
    val state = rememberSwipeToDismissBoxState(confirmValueChange = { v ->
        when (v) {
            SwipeToDismissBoxValue.StartToEnd -> onAllow()
            SwipeToDismissBoxValue.EndToStart -> onDeny()
            SwipeToDismissBoxValue.Settled -> {}
        }
        false
    })
    SwipeToDismissBox(
        state,
        backgroundContent = {
            val toAllow = state.dismissDirection == SwipeToDismissBoxValue.StartToEnd
            val toDeny = state.dismissDirection == SwipeToDismissBoxValue.EndToStart
            val tint = if (toAllow) Palette.good else if (toDeny) Palette.bad else Color.Transparent
            Row(
                Modifier.fillMaxSize().clip(Palette.skin.cardShape).background(tint.copy(alpha = 0.22f)).padding(horizontal = 24.dp),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = if (toDeny) Arrangement.End else Arrangement.Start,
            ) {
                if (toAllow || toDeny) Text(
                    stringResource(if (toAllow) R.string.allow else R.string.deny),
                    color = tint, fontWeight = FontWeight.Bold, fontSize = 16.sp,
                )
            }
        },
    ) { content() }
}

/** The command, the diff or the plan: a few lines, and the rest on a tap. */
@Composable
private fun Detail(text: String, mono: Boolean) {
    if (text.isBlank()) return
    var open by remember { mutableStateOf(false) }
    val long = text.lines().size > 10 || text.length > 600
    Column(
        Modifier.fillMaxWidth().clip(Palette.skin.inner(12)).background(Palette.night)
            .clickable(enabled = long) { open = !open }.padding(12.dp)
    ) {
        if (mono) {
            Row(Modifier.horizontalScroll(rememberScrollState())) {
                Column {
                    for (line in (if (open || !long) text.lines() else text.lines().take(10))) {
                        val color = when {
                            line.startsWith("+ ") -> Palette.good
                            line.startsWith("- ") -> Palette.bad
                            line.startsWith("$ ") -> Palette.info
                            else -> Palette.text
                        }
                        Text(line, fontFamily = Palette.mono, fontSize = 12.sp, color = color, softWrap = false, style = TextStyle(textDirection = TextDirection.Ltr))
                    }
                }
            }
        } else {
            Text(
                text, color = Palette.text, fontSize = 14.sp, lineHeight = 20.sp,
                maxLines = if (open || !long) Int.MAX_VALUE else 10, overflow = TextOverflow.Ellipsis,
            )
        }
        if (long) Text(
            stringResource(if (open) R.string.show_less else R.string.show_more), color = Palette.accent, fontSize = 12.sp,
            modifier = Modifier.padding(top = 6.dp),
        )
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun Plan(request: Request, busy: Boolean, send: (String, JSONObject.() -> Unit) -> Unit) {
    val ground = Palette.tone("waiting")
    var feedback by remember(request.id) { mutableStateOf("") }
    Column(
        Modifier.fillMaxWidth().heightIn(max = 420.dp).clip(Palette.skin.inner(12)).background(Palette.night)
            .verticalScroll(rememberScrollState()).padding(12.dp)
    ) {
        MarkdownText(request.detail)
    }
    OutlinedTextField(
        value = feedback, onValueChange = { feedback = it },
        placeholder = { Text(stringResource(R.string.plan_feedback)) },
        modifier = Modifier.fillMaxWidth(), minLines = 1, maxLines = 4,
    )
    FlowRow(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp, Alignment.End)) {
        OutlinedButton(
            shape = Palette.button,
            onClick = { send("keepPlanning") { put("feedback", feedback) } }, enabled = !busy,
            border = BorderStroke(1.dp, Palette.warn.copy(alpha = 0.6f)),
            colors = ButtonDefaults.outlinedButtonColors(contentColor = Palette.warn.on(ground)),
        ) { Text(stringResource(R.string.keep_planning)) }
        if (request.canAlways) OutlinedButton(
            shape = Palette.button,
            onClick = { send("always") {} }, enabled = !busy,
            border = BorderStroke(1.dp, Palette.good.copy(alpha = 0.6f)),
            colors = ButtonDefaults.outlinedButtonColors(contentColor = Palette.good.on(ground)),
        ) { Text(stringResource(R.string.approve_auto)) }
        Button(
            shape = Palette.button,
            onClick = { send("allow") {} }, enabled = !busy,
            colors = ButtonDefaults.buttonColors(containerColor = Palette.allow, contentColor = Palette.onAllow),
        ) { Text(stringResource(R.string.approve), fontWeight = FontWeight.Bold) }
    }
}

/** Claude's questions: pick one option (or several), then send them all. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun Questions(request: Request, busy: Boolean, submit: (JSONObject) -> Unit) {
    val picks = remember(request.id) { mutableStateMapOf<String, List<String>>() }
    for (q in request.questions) {
        Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
            if (q.header.isNotBlank()) Tag(q.header, Palette.info, Palette.tone("waiting"))
            Text(q.question, color = Palette.text, fontSize = 15.sp, fontWeight = FontWeight.Medium)
            for (o in q.options) {
                val chosen = picks[q.question].orEmpty().contains(o.label)
                Row(
                    Modifier.fillMaxWidth().clip(Palette.skin.inner(10))
                        .background(if (chosen) Palette.accent.copy(alpha = 0.14f) else Color.Transparent)
                        .clickable {
                            val now = picks[q.question].orEmpty()
                            picks[q.question] = if (q.multiSelect) (if (chosen) now - o.label else now + o.label) else listOf(o.label)
                        }
                        .padding(vertical = 4.dp, horizontal = 4.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    if (q.multiSelect) Checkbox(checked = chosen, onCheckedChange = null)
                    else RadioButton(selected = chosen, onClick = null)
                    Spacer(Modifier.width(10.dp))
                    Column(Modifier.weight(1f)) {
                        Text(o.label, color = Palette.text, fontSize = 14.sp)
                        if (o.description.isNotBlank()) Text(o.description, color = Palette.dim, fontSize = 12.sp)
                    }
                }
            }
        }
    }
    val complete = request.questions.isNotEmpty() && request.questions.all { picks[it.question].orEmpty().isNotEmpty() }
    FlowRow(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp, Alignment.End)) {
        Button(
            shape = Palette.button,
            onClick = {
                val answers = JSONObject()
                for (q in request.questions) {
                    val p = picks[q.question].orEmpty()
                    answers.put(q.question, if (q.multiSelect) JSONArray(p) else p.first())
                }
                submit(answers)
            },
            enabled = complete && !busy,
        ) { Text(stringResource(R.string.send_answer), fontWeight = FontWeight.Bold) }
    }
}

/** A session in the list: its light, its project, what it does now. */
@Composable
fun SessionRow(session: Session, now: Long, onClick: () -> Unit) {
    val ground = Palette.tone(session.status)
    LookCard(Modifier.fillMaxWidth().clickable(onClick = onClick), status = session.status) {
        Row(Modifier.padding(14.dp), verticalAlignment = Alignment.CenterVertically) {
            StatusLight(session.status)
            Spacer(Modifier.width(12.dp))
            Column(Modifier.weight(1f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(
                        session.project.ifEmpty { session.agentName }, color = Palette.text, fontSize = 16.sp,
                        fontWeight = FontWeight.SemiBold, fontFamily = Palette.head, maxLines = 1, overflow = TextOverflow.Ellipsis,
                        modifier = Modifier.weight(1f, fill = false),
                    )
                    Spacer(Modifier.width(8.dp))
                    Text(session.agentName, color = Palette.parse(session.agentColor, ground = ground), fontSize = 12.sp, maxLines = 1)
                }
                Text(
                    session.activity, color = Palette.dim, fontSize = 13.sp, maxLines = 1, overflow = TextOverflow.Ellipsis,
                )
                // How far along its own list of tasks it is.
                if (session.tasks.isNotEmpty()) {
                    val done = session.tasks.count { it.status == "completed" }
                    Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.padding(top = 6.dp)) {
                        Gauge(done.toFloat() / session.tasks.size, Palette.status(session.status), Modifier.weight(1f))
                        Text("$done/${session.tasks.size}", color = Palette.dim, fontSize = 11.sp, modifier = Modifier.padding(start = 8.dp))
                    }
                }
            }
            Spacer(Modifier.width(8.dp))
            Column(horizontalAlignment = Alignment.End) {
                Text(ago(session.updatedAt, now), color = Palette.faint.on(ground), fontSize = 11.sp)
                if (session.added + session.removed > 0) Row {
                    Text("+${session.added}", color = Palette.good.on(ground), fontSize = 12.sp, fontFamily = Palette.mono)
                    Spacer(Modifier.width(4.dp))
                    Text("−${session.removed}", color = Palette.bad.on(ground), fontSize = 12.sp, fontFamily = Palette.mono)
                }
            }
        }
    }
}

/** A session's light; while it works, a ring pulses out of it. */
@Composable
private fun StatusLight(status: String) {
    val color = Palette.status(status)
    Box(Modifier.size(18.dp), contentAlignment = Alignment.Center) {
        if (status == "working" || status == "waiting") {
            val t by rememberInfiniteTransition(label = "pulse").animateFloat(
                0f, 1f, infiniteRepeatable(tween(if (status == "waiting") 900 else 1400)), label = "ring",
            )
            Box(
                Modifier.size((10 + 8 * t).dp).clip(CircleShape).background(color.copy(alpha = 0.45f * (1 - t)))
            )
        }
        Dot(color, 10.dp)
    }
}
