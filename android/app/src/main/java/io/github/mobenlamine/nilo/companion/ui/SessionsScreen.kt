package io.github.mobenlamine.nilo.companion.ui

import androidx.compose.ui.text.style.TextDirection
import androidx.compose.ui.text.TextStyle
import android.widget.Toast
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.imePadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.Button
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.mobenlamine.nilo.companion.Chat
import io.github.mobenlamine.nilo.companion.Nilo
import io.github.mobenlamine.nilo.companion.PastSession
import io.github.mobenlamine.nilo.companion.R
import io.github.mobenlamine.nilo.companion.objects
import kotlinx.coroutines.launch
import org.json.JSONObject

/** Start a session on the computer, or find an old one, read it and take it up again. */
@Composable
fun SessionsScreen(computerId: String, onStarted: () -> Unit, onBack: () -> Unit) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var reading by remember { mutableStateOf<PastSession?>(null) }
    val started = stringResource(R.string.session_started)
    val failed = stringResource(R.string.session_failed)
    fun resume(s: PastSession) = scope.launch {
        val ok = Nilo.ask(computerId, "resume", JSONObject().put("id", s.id)) != null
        Toast.makeText(context, if (ok) started else failed, Toast.LENGTH_LONG).show()
        if (ok) onStarted()
    }
    reading?.let { s ->
        BackHandler { reading = null }
        PastScreen(computerId, s, onResume = { resume(s) }) { reading = null }
        return
    }

    var folders by remember { mutableStateOf<List<Pair<String, String>>?>(null) }
    var folder by rememberSaveable { mutableStateOf<String?>(null) }
    var prompt by rememberSaveable { mutableStateOf("") }
    var busy by remember { mutableStateOf(false) }
    var words by rememberSaveable { mutableStateOf("") }
    var search by rememberSaveable { mutableIntStateOf(0) }
    var found by remember { mutableStateOf<List<PastSession>?>(null) }
    LaunchedEffect(Unit) {
        folders = Nilo.ask(computerId, "folders")?.optJSONArray("folders").objects().map { it.optString("path") to it.optString("name") }
        if (folder == null) folder = folders?.firstOrNull()?.first
    }
    LaunchedEffect(search) {
        found = null
        found = Nilo.ask(computerId, "find", JSONObject().put("words", words), timeoutMs = 25_000)?.optJSONArray("found").objects().map(PastSession::parse)
    }

    LazyColumn(Modifier.fillMaxSize().imePadding(), contentPadding = PaddingValues(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
        item(key = "title") { Title(stringResource(R.string.sessions_door), onBack) }
        item(key = "new") {
            LookCard(Modifier.fillMaxWidth()) {
                Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text(stringResource(R.string.new_session), color = Palette.text, fontSize = 17.sp, fontWeight = FontWeight.SemiBold, fontFamily = Palette.head)
                    val list = folders
                    if (list != null && list.isEmpty()) Text(stringResource(R.string.no_folders), color = Palette.dim, fontSize = 14.sp)
                    if (!list.isNullOrEmpty()) {
                        Choices(list.map { it.second }, list.indexOfFirst { it.first == folder }) { folder = list[it].first }
                        Text(folder.orEmpty(), color = Palette.faint, fontSize = 12.sp, fontFamily = Palette.mono, maxLines = 1, overflow = TextOverflow.Ellipsis, style = TextStyle(textDirection = TextDirection.Ltr))
                        OutlinedTextField(
                            prompt, { prompt = it }, Modifier.fillMaxWidth(), minLines = 2, maxLines = 8,
                            placeholder = { Text(stringResource(R.string.new_session_hint)) },
                            trailingIcon = { MicButton { prompt = prompt.plusSaid(it) } },
                        )
                        Button(shape = Palette.button, enabled = !busy && folder != null, onClick = {
                            busy = true
                            scope.launch {
                                val ok = Nilo.ask(computerId, "launch", JSONObject().put("folder", folder).put("prompt", prompt.trim())) != null
                                Toast.makeText(context, if (ok) started else failed, Toast.LENGTH_LONG).show()
                                busy = false
                                if (ok) {
                                    prompt = ""
                                    onStarted()
                                }
                            }
                        }) { Text(stringResource(R.string.start), fontWeight = FontWeight.Bold) }
                    }
                }
            }
        }
        item(key = "search") {
            OutlinedTextField(
                words, { words = it }, Modifier.fillMaxWidth(), singleLine = true, label = { Text(stringResource(R.string.find_session)) },
                keyboardOptions = KeyboardOptions(imeAction = ImeAction.Search), keyboardActions = KeyboardActions(onSearch = { search++ }),
                trailingIcon = { MicButton { words = it; search++ } },
            )
        }
        val list = found
        if (list == null || list.isEmpty()) item(key = "none") {
            Text(stringResource(if (list == null) R.string.searching else R.string.none_found), color = Palette.dim, fontSize = 14.sp, modifier = Modifier.padding(4.dp))
        }
        items(list.orEmpty(), key = { it.id }) { s ->
            LookCard(Modifier.fillMaxWidth().clickable(role = Role.Button) { reading = s }) {
                Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                    Row {
                        Text(s.project, color = Palette.accent, fontSize = 13.sp, fontWeight = FontWeight.SemiBold, modifier = Modifier.weight(1f), maxLines = 1, overflow = TextOverflow.Ellipsis)
                        Text(ago(s.at, 0), color = Palette.faint, fontSize = 11.sp)
                    }
                    Text(s.title, color = Palette.text, fontSize = 14.sp, maxLines = 3, overflow = TextOverflow.Ellipsis)
                }
            }
        }
    }
}

/** What was said in a past session. */
@Composable
private fun PastScreen(computerId: String, s: PastSession, onResume: () -> Unit, onBack: () -> Unit) {
    var turns by remember(s.id) { mutableStateOf<List<Pair<Boolean, String>>?>(null) }
    LaunchedEffect(s.id) {
        turns = Nilo.ask(computerId, "read", JSONObject().put("id", s.id), timeoutMs = 20_000)?.optString("text")?.let(::turns).orEmpty()
    }
    LazyColumn(Modifier.fillMaxSize(), contentPadding = PaddingValues(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
        item { Title(s.project, onBack) { TextButton(onClick = onResume) { Text(stringResource(R.string.take_up), color = Palette.accent, fontWeight = FontWeight.Bold) } } }
        item { Text(s.title, color = Palette.dim, fontSize = 14.sp) }
        val list = turns
        if (list == null || list.isEmpty()) item {
            Text(stringResource(if (list == null) R.string.searching else R.string.nothing_said), color = Palette.dim, fontSize = 14.sp)
        }
        itemsIndexed(list.orEmpty()) { i, (mine, text) -> Bubble(mine, text, "past:${s.id}:$i") }
    }
}

/** A conversation as the computer writes it ("## User", "## Claude"), cut into who said what. */
internal fun turns(text: String): List<Pair<Boolean, String>> {
    val out = mutableListOf<Pair<Boolean, StringBuilder>>()
    for (line in text.lines()) when (line.trimStart('…')) {
        "## User" -> out += true to StringBuilder()
        "## Claude" -> out += false to StringBuilder()
        // The start is cut: whoever was speaking, it was most likely Claude.
        else -> (out.lastOrNull() ?: (false to StringBuilder()).also { out += it }).second.appendLine(line)
    }
    return out.map { it.first to it.second.toString().trim() }.filter { it.second.isNotEmpty() }
}

/** Something said, by you or by Claude. */
@Composable
internal fun Bubble(mine: Boolean, text: String, key: String) {
    Column(Modifier.fillMaxWidth(), horizontalAlignment = if (mine) Alignment.End else Alignment.Start) {
        Column(
            Modifier.padding(start = if (mine) 40.dp else 0.dp).clip(Palette.skin.inner(18))
                .background(if (mine) Palette.accent.copy(alpha = 0.18f) else Palette.card).padding(12.dp),
        ) {
            if (mine) Text(text, color = Palette.text, fontSize = 15.sp, lineHeight = 21.sp) else MarkdownText(text)
        }
        if (!mine) Row {
            ReadButton(key, text)
            CopyButton(text)
        }
    }
}

// ---------------------------------------------------------------- the chat

/** The island's own chat with Claude, from here. */
@Composable
fun ChatScreen(computerId: String, onBack: () -> Unit) {
    val scope = rememberCoroutineScope()
    val list = rememberLazyListState()
    var chat by remember { mutableStateOf<Chat?>(null) }
    var text by rememberSaveable { mutableStateOf("") }
    var failed by remember { mutableStateOf(false) }
    suspend fun ask(body: JSONObject = JSONObject()): Boolean {
        val answer = Nilo.ask(computerId, "chat", body)?.let(Chat::parse)
        failed = answer == null
        if (answer != null) chat = answer
        return answer != null
    }
    WhileShown(computerId, { if (chat?.busy == true) 700 else 5_000 }) { ask() }
    val messages = chat?.messages.orEmpty()
    val busy = chat?.busy == true
    LaunchedEffect(messages.size, messages.lastOrNull()?.text?.length) { if (messages.isNotEmpty()) list.scrollToItem(messages.size, Int.MAX_VALUE / 2) }
    Column(Modifier.fillMaxSize().imePadding()) {
        LazyColumn(Modifier.weight(1f), state = list, contentPadding = PaddingValues(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
            item {
                Title(stringResource(R.string.chat), onBack) {
                    if (messages.isNotEmpty()) TextButton(onClick = { scope.launch { ask(JSONObject().put("action", "clear")) } }) { Text(stringResource(R.string.chat_new), color = Palette.accent) }
                }
            }
            if (messages.isEmpty()) item {
                Column(Modifier.fillMaxWidth().padding(24.dp), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(10.dp)) {
                    Mascot(if (busy) "thinking" else "idle", 120.dp)
                    Text(stringResource(if (failed) R.string.desk_failed else R.string.chat_empty), color = Palette.dim, fontSize = 14.sp)
                }
            }
            itemsIndexed(messages) { i, m -> Bubble(m.mine, m.text, "chat:$i") }
            if (busy) item { Text(stringResource(R.string.chat_busy), color = Palette.dim, fontSize = 13.sp) }
        }
        Row(Modifier.fillMaxWidth().padding(horizontal = 16.dp, vertical = 8.dp), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(
                text, { text = it }, Modifier.weight(1f), maxLines = 5, placeholder = { Text(stringResource(R.string.chat_hint)) },
                trailingIcon = { MicButton { text = text.plusSaid(it) } },
            )
            if (busy) Button(shape = Palette.button, onClick = { scope.launch { ask(JSONObject().put("action", "stop")) } }) { Text(stringResource(R.string.stop)) }
            else Button(shape = Palette.button, enabled = text.isNotBlank(), onClick = {
                val said = text.trim()
                text = ""
                scope.launch { if (!ask(JSONObject().put("text", said))) text = said }
            }) { Text(stringResource(R.string.send_answer)) }
        }
    }
}
