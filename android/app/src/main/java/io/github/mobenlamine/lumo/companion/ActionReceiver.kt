package io.github.mobenlamine.lumo.companion

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.widget.Toast
import org.json.JSONObject

/** A button on a request's notification: Allow, Deny, Approve, an answer… */
class ActionReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        val requestId = intent.getStringExtra(EXTRA_REQUEST) ?: return
        val action = intent.getStringExtra(EXTRA_ACTION) ?: return
        val question = intent.getStringExtra(EXTRA_QUESTION)
        val label = intent.getStringExtra(EXTRA_LABEL)
        val pending = goAsync()
        Lumo.launch {
            try {
                val ok = Lumo.act(requestId, action) {
                    if (action == "answer" && question != null && label != null) put("answers", JSONObject().put(question, label))
                }
                if (!ok) Toast.makeText(context, R.string.answer_failed, Toast.LENGTH_LONG).show()
            } finally {
                pending.finish()
            }
        }
    }

    companion object {
        const val EXTRA_REQUEST = "request"
        const val EXTRA_ACTION = "action"
        const val EXTRA_QUESTION = "question"
        const val EXTRA_LABEL = "label"
    }
}
