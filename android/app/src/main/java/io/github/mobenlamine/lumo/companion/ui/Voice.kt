package io.github.mobenlamine.lumo.companion.ui

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.speech.RecognizerIntent
import android.speech.tts.TextToSpeech
import android.speech.tts.UtteranceProgressListener
import android.widget.Toast
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.size
import androidx.compose.material3.IconButton
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.platform.LocalClipboardManager
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import io.github.mobenlamine.lumo.companion.Markdown
import io.github.mobenlamine.lumo.companion.R
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

/** Dictate: the phone's own speech recognition, and what it understood goes to [onText]. */
@Composable
fun MicButton(onText: (String) -> Unit) {
    val context = LocalContext.current
    val launcher = rememberLauncherForActivityResult(ActivityResultContracts.StartActivityForResult()) { result ->
        val said = result.data?.takeIf { result.resultCode == Activity.RESULT_OK }?.getStringArrayListExtra(RecognizerIntent.EXTRA_RESULTS)?.firstOrNull()
        if (!said.isNullOrBlank()) onText(said.trim())
    }
    val label = stringResource(R.string.dictate)
    val missing = stringResource(R.string.dictate_missing)
    IconButton(onClick = {
        val ask = Intent(RecognizerIntent.ACTION_RECOGNIZE_SPEECH)
            .putExtra(RecognizerIntent.EXTRA_LANGUAGE_MODEL, RecognizerIntent.LANGUAGE_MODEL_FREE_FORM)
            .putExtra(RecognizerIntent.EXTRA_PROMPT, label)
        if (runCatching { launcher.launch(ask) }.isFailure) Toast.makeText(context, missing, Toast.LENGTH_LONG).show()
    }) {
        val color = Palette.accent
        Canvas(Modifier.size(22.dp).semantics { contentDescription = label }) {
            val u = size.width / 24
            val pen = Stroke(1.9f * u, cap = StrokeCap.Round)
            drawRoundRect(color, Offset(9 * u, 3 * u), Size(6 * u, 11 * u), CornerRadius(3 * u), style = pen)
            drawArc(color, 0f, 180f, false, Offset(5.5f * u, 5 * u), Size(13 * u, 13 * u), style = pen)
            drawLine(color, Offset(12 * u, 18 * u), Offset(12 * u, 21 * u), 1.9f * u, StrokeCap.Round)
        }
    }
}

/** What was typed, and then what was said. */
internal fun String.plusSaid(said: String) = if (isBlank()) said else trimEnd() + " " + said

/** Reads an answer aloud, one at a time. */
object Reader {
    private var voice: TextToSpeech? = null
    private val _reading = MutableStateFlow<String?>(null)
    /** What is being read, by the key it was given. */
    val reading: StateFlow<String?> = _reading.asStateFlow()

    fun toggle(context: Context, key: String, text: String) {
        if (_reading.value == key) return stop()
        _reading.value = key
        val say = { v: TextToSpeech ->
            // The engine takes a few thousand characters at a time: a paragraph after the other.
            val parts = Markdown.plain(text).split("\n").flatMap { it.chunked(3000) }.filter { it.isNotBlank() }
            v.stop()
            parts.forEachIndexed { i, p -> v.speak(p, if (i == 0) TextToSpeech.QUEUE_FLUSH else TextToSpeech.QUEUE_ADD, null, if (i == parts.lastIndex) key else "$key/$i") }
            if (parts.isEmpty()) _reading.value = null
        }
        voice?.let { return say(it) }
        voice = TextToSpeech(context.applicationContext) { status ->
            val v = voice
            if (status != TextToSpeech.SUCCESS || v == null) {
                _reading.value = null
                voice = null
                return@TextToSpeech
            }
            v.setOnUtteranceProgressListener(object : UtteranceProgressListener() {
                override fun onStart(id: String?) {}
                override fun onDone(id: String?) { if (id == _reading.value) _reading.value = null }
                @Deprecated("Deprecated in Java")
                override fun onError(id: String?) { _reading.value = null }
            })
            if (_reading.value == key) say(v)
        }
    }

    fun stop() {
        _reading.value = null
        voice?.stop()
    }
}

/** "Read aloud", or "Stop" while it reads this. */
@Composable
fun ReadButton(key: String, text: String) {
    val context = LocalContext.current
    val reading by Reader.reading.collectAsStateWithLifecycle()
    TextButton(onClick = { Reader.toggle(context, key, text) }) {
        Text(stringResource(if (reading == key) R.string.stop_reading else R.string.read_aloud), color = Palette.accent, fontSize = 13.sp)
    }
}

/** Puts a text on this phone's clipboard. */
@Composable
fun CopyButton(text: String) {
    val clipboard = LocalClipboardManager.current
    TextButton(onClick = { clipboard.setText(AnnotatedString(text)) }) { Text(stringResource(R.string.copy), color = Palette.accent, fontSize = 13.sp) }
}
