package io.github.mobenlamine.lumo.wear

import android.content.Context
import com.google.android.gms.wearable.MessageClient
import com.google.android.gms.wearable.Wearable
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.tasks.await
import kotlinx.coroutines.withTimeoutOrNull
import org.json.JSONObject

/** The phone, which holds the link to the computers: the watch hands it answers, and asks it questions. */
object Phone {
    private var asked = System.currentTimeMillis()

    /** Hands an answer to the phone, which passes it on to the computer. */
    suspend fun tell(context: Context, body: JSONObject): Boolean = send(context, WatchState.ACT_PATH, body)

    /** Asks the computer something, through the phone (its askFor in WearBridge); null when it doesn't answer. */
    suspend fun ask(context: Context, computer: String, what: String, body: JSONObject = JSONObject()): JSONObject? {
        val n = ++asked
        val answer = CompletableDeferred<JSONObject?>()
        val listener = MessageClient.OnMessageReceivedListener { event ->
            if (event.path == WatchState.ANSWER_PATH) {
                val o = runCatching { JSONObject(String(event.data, Charsets.UTF_8)) }.getOrNull()
                if (o?.optLong("n") == n) answer.complete(o.optJSONObject("answer"))
            }
        }
        val client = Wearable.getMessageClient(context)
        return try {
            client.addListener(listener).await()
            val question = JSONObject().put("n", n).put("computer", computer).put("what", what).put("body", body)
            if (send(context, WatchState.ASK_PATH, question)) withTimeoutOrNull(15_000) { answer.await() } else null
        } catch (e: kotlinx.coroutines.CancellationException) {
            throw e
        } catch (e: Exception) {
            null
        } finally {
            client.removeListener(listener)
        }
    }

    private suspend fun send(context: Context, path: String, body: JSONObject): Boolean = try {
        val nodes = Wearable.getNodeClient(context).connectedNodes.await()
        for (n in nodes) Wearable.getMessageClient(context).sendMessage(n.id, path, body.toString().toByteArray()).await()
        nodes.isNotEmpty()
    } catch (e: kotlinx.coroutines.CancellationException) {
        throw e
    } catch (e: Exception) {
        false
    }
}
