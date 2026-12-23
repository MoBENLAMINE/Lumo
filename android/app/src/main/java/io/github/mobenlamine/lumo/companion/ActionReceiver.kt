package io.github.mobenlamine.lumo.companion

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.widget.Toast
import androidx.core.app.RemoteInput
import org.json.JSONObject

/** A button on a notification or the widget: Allow, Deny, Approve, an answer, plan feedback, or a reply to a finished session. */
class ActionReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        val computer = intent.getStringExtra(EXTRA_COMPUTER) ?: return
        val requestId = intent.getStringExtra(EXTRA_REQUEST) ?: return
        val action = intent.getStringExtra(EXTRA_ACTION) ?: return
        val question = intent.getStringExtra(EXTRA_QUESTION)
        val label = intent.getStringExtra(EXTRA_LABEL)
        val feedback = RemoteInput.getResultsFromIntent(intent)?.getCharSequence(Notifier.KEY_FEEDBACK)?.toString()
        if (action == "prompt") {
            val pending = goAsync()
            Lumo.launch {
                try {
                    val ok = !feedback.isNullOrBlank() && Lumo.tell(computer, requestId, feedback) != null
                    Notifier.replied(context, computer, requestId, ok)
                    if (!ok) Toast.makeText(context, R.string.tell_failed, Toast.LENGTH_LONG).show()
                } finally {
                    pending.finish()
                }
            }
            return
        }
        // A guarded Allow never comes from a notification (it isn't offered there): refuse one anyway.
        val request = Lumo.computer(computer)?.state?.value?.requests?.firstOrNull { it.id == requestId }
        if ((action == "allow" || action == "always") && request != null && Prefs.needsBiometric(request)) return
        val pending = goAsync()
        Lumo.launch {
            try {
                val ok = Lumo.act(computer, requestId, action) {
                    if (action == "answer" && question != null && label != null) put("answers", JSONObject().put(question, label))
                    if (action == "keepPlanning" && !feedback.isNullOrBlank()) put("feedback", feedback)
                }
                if (!ok) Toast.makeText(context, R.string.answer_failed, Toast.LENGTH_LONG).show()
            } finally {
                pending.finish()
            }
        }
    }

    companion object {
        const val EXTRA_COMPUTER = "computer"
        const val EXTRA_REQUEST = "request"
        const val EXTRA_ACTION = "action"
        const val EXTRA_QUESTION = "question"
        const val EXTRA_LABEL = "label"
    }
}
