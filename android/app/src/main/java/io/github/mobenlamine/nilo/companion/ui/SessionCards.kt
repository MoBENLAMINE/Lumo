package io.github.mobenlamine.nilo.companion.ui

import android.content.Intent
import android.net.Uri
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextDecoration
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import io.github.mobenlamine.nilo.companion.Prefs
import io.github.mobenlamine.nilo.companion.PullRequest
import io.github.mobenlamine.nilo.companion.R
import io.github.mobenlamine.nilo.companion.Subagent
import io.github.mobenlamine.nilo.companion.Task

// What the island knows of a session beyond its last words.

/** How full Claude's memory of the session is: past 80 %, it will soon sum it up. */
@Composable
internal fun ContextGauge(percent: Int) = Column(Modifier.semantics(mergeDescendants = true) {}, verticalArrangement = Arrangement.spacedBy(5.dp)) {
    Row {
        Text(stringResource(R.string.context), color = Palette.dim, fontSize = 13.sp, modifier = Modifier.weight(1f))
        Text("\u2066$percent %\u2069", color = Palette.dim, fontSize = 13.sp)
    }
    Gauge(percent / 100f, if (percent >= 80) Palette.warn else Palette.info)
}

@Composable
internal fun TasksCard(tasks: List<Task>) = LookCard(Modifier.fillMaxWidth()) {
    val done = tasks.count { it.status == "completed" }
    Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Text(stringResource(R.string.tasks, done, tasks.size), color = Palette.dim, fontSize = 13.sp, fontWeight = FontWeight.SemiBold)
        Gauge(done.toFloat() / tasks.size, Palette.good)
        for (t in tasks) Row(Modifier.semantics(mergeDescendants = true) {}, verticalAlignment = Alignment.Top) {
            val over = t.status == "completed"
            Box(Modifier.padding(top = 6.dp)) { Dot(if (over) Palette.good else if (t.status == "in_progress") Palette.info else Palette.line, 8.dp) }
            Spacer(Modifier.width(10.dp))
            Text(
                t.text, color = if (over) Palette.dim else Palette.text, fontSize = 14.sp, lineHeight = 19.sp,
                fontWeight = if (t.status == "in_progress") FontWeight.SemiBold else FontWeight.Normal,
                textDecoration = if (over) TextDecoration.LineThrough else null,
            )
        }
    }
}

@Composable
internal fun SubagentsCard(agents: List<Subagent>, now: Long) = LookCard(Modifier.fillMaxWidth()) {
    Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Text(stringResource(R.string.subagents), color = Palette.dim, fontSize = 13.sp, fontWeight = FontWeight.SemiBold)
        for (a in agents.takeLast(8)) Row(Modifier.semantics(mergeDescendants = true) {}, verticalAlignment = Alignment.Top) {
            Box(Modifier.padding(top = 6.dp)) { Dot(if (a.running) Palette.info else Palette.good, 8.dp) }
            Spacer(Modifier.width(10.dp))
            Column(Modifier.weight(1f)) {
                Text(a.type, color = Palette.text, fontSize = 14.sp, fontWeight = FontWeight.SemiBold)
                if (a.text.isNotBlank()) Text(a.text, color = Palette.dim, fontSize = 13.sp, maxLines = 3, overflow = TextOverflow.Ellipsis)
            }
            Text(ago(if (a.running) a.startedAt else a.endedAt, now), color = Palette.faint, fontSize = 11.sp)
        }
    }
}

@Composable
internal fun PullRequestCard(pr: PullRequest) {
    val context = LocalContext.current
    LookCard(
        Modifier.fillMaxWidth().clickable(role = Role.Button) {
            if (pr.url.startsWith("https://")) runCatching { context.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(pr.url))) }
        },
    ) {
        Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("PR #${pr.number}", color = Palette.accent, fontSize = 13.sp, fontWeight = FontWeight.Bold, modifier = Modifier.weight(1f))
                when {
                    pr.state == "MERGED" -> Tag(stringResource(R.string.pr_merged), Palette.good)
                    pr.state == "CLOSED" -> Tag(stringResource(R.string.pr_closed), Palette.bad)
                    pr.draft -> Tag(stringResource(R.string.pr_draft), Palette.dim)
                    pr.review == "APPROVED" -> Tag(stringResource(R.string.pr_approved), Palette.good)
                    pr.review == "CHANGES_REQUESTED" -> Tag(stringResource(R.string.pr_changes), Palette.warn)
                }
                when (pr.checks) {
                    "pass" -> Tag(stringResource(R.string.checks_pass), Palette.good)
                    "fail" -> Tag(stringResource(R.string.checks_fail), Palette.bad)
                    "pending" -> Tag(stringResource(R.string.checks_pending, pr.passed, pr.total), Palette.info)
                }
            }
            Text(pr.title, color = Palette.text, fontSize = 15.sp)
        }
    }
}

/** One tap for what is said most: the app's own, and yours. Holding one of yours takes it off. */
@OptIn(ExperimentalFoundationApi::class)
@Composable
internal fun QuickReplies(typed: String, onPick: (String) -> Unit) {
    val mine by Prefs.replies.collectAsStateWithLifecycle()
    Row(Modifier.horizontalScroll(rememberScrollState()), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
        @Composable
        fun Chip(text: String, strong: Boolean = false, onHold: (() -> Unit)? = null, onTap: () -> Unit) = Text(
            text, color = if (strong) Palette.accent else Palette.text, fontSize = 13.sp, maxLines = 1,
            modifier = Modifier.clip(Palette.skin.chipShape).background(Palette.cardHigh)
                .combinedClickable(role = Role.Button, onLongClick = onHold, onClick = onTap).padding(horizontal = 12.dp, vertical = 9.dp),
        )
        val fresh = typed.trim()
        if (fresh.isNotEmpty() && fresh.length <= 80 && fresh !in mine) Chip(stringResource(R.string.reply_keep), strong = true) { Prefs.setReplies(mine + fresh) }
        for (r in mine) Chip(r, onHold = { Prefs.setReplies(mine - r) }) { onPick(r) }
        for (id in listOf(R.string.reply_continue, R.string.reply_tests, R.string.reply_commit, R.string.reply_explain)) {
            val text = stringResource(id)
            Chip(text) { onPick(text) }
        }
    }
}
