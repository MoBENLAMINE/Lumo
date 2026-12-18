package io.github.mobenlamine.lumo.companion

import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Context
import android.content.Intent
import android.graphics.Color
import androidx.core.app.NotificationCompat
import androidx.core.app.NotificationManagerCompat

/** Notifications: one per waiting request (with its answers as buttons), and finished sessions. */
object Notifier {
    const val CHANNEL_REQUESTS = "requests"
    const val CHANNEL_SESSIONS = "sessions"
    const val CHANNEL_SERVICE = "service"
    const val SERVICE_ID = 1
    private const val REQUEST_ID = 2
    private const val SESSION_ID = 3
    private const val ACCENT = 0xFFD97757.toInt()

    private val posted = mutableSetOf<String>()

    fun createChannels(context: Context) {
        val nm = context.getSystemService(NotificationManager::class.java)
        nm.createNotificationChannel(
            NotificationChannel(CHANNEL_REQUESTS, context.getString(R.string.channel_requests), NotificationManager.IMPORTANCE_HIGH).apply {
                description = context.getString(R.string.channel_requests_about)
                enableLights(true)
                lightColor = Color.rgb(0xD9, 0x77, 0x57)
            }
        )
        nm.createNotificationChannel(
            NotificationChannel(CHANNEL_SESSIONS, context.getString(R.string.channel_sessions), NotificationManager.IMPORTANCE_DEFAULT).apply {
                description = context.getString(R.string.channel_sessions_about)
            }
        )
        nm.createNotificationChannel(
            NotificationChannel(CHANNEL_SERVICE, context.getString(R.string.channel_service), NotificationManager.IMPORTANCE_MIN).apply {
                description = context.getString(R.string.channel_service_about)
                setShowBadge(false)
            }
        )
    }

    fun openApp(context: Context): PendingIntent = PendingIntent.getActivity(
        context, 0,
        Intent(context, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP or Intent.FLAG_ACTIVITY_CLEAR_TOP),
        PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT,
    )

    @Synchronized
    fun update(context: Context, previous: LumoState?, state: LumoState, inFront: Boolean) {
        val nm = NotificationManagerCompat.from(context)
        val ids = state.requests.map { it.id }.toSet()
        // Answered on the computer, or gone: the notification goes too.
        for (id in posted.toList()) if (id !in ids) {
            nm.cancel(id, REQUEST_ID)
            posted.remove(id)
        }
        if (inFront) return
        for (r in state.requests) if (r.id !in posted) {
            notify(nm, r.id, REQUEST_ID, requestNotification(context, r))
            posted.add(r.id)
        }
        if (previous == null) return
        val before = previous.sessions.associateBy { it.id }
        for (s in state.sessions) {
            val was = before[s.id]?.status ?: continue
            if (was == s.status || (s.status != "done" && s.status != "error")) continue
            val title = context.getString(if (s.status == "done") R.string.notif_done else R.string.notif_failed, s.project.ifEmpty { s.agentName })
            val text = s.lastMessage.ifEmpty { s.prompt }
            notify(
                nm, s.id, SESSION_ID,
                NotificationCompat.Builder(context, CHANNEL_SESSIONS)
                    .setSmallIcon(R.drawable.ic_notification)
                    .setColor(ACCENT)
                    .setContentTitle(title)
                    .setContentText(text)
                    .setStyle(NotificationCompat.BigTextStyle().bigText(text.take(800)))
                    .setContentIntent(openApp(context))
                    .setAutoCancel(true)
                    .build(),
            )
        }
    }

    /** The screen went away: requests waiting since then get their notification now. */
    fun catchUp(context: Context) {
        Lumo.state.value?.let { update(context, null, it, inFront = false) }
    }

    fun cancelRequest(context: Context, requestId: String) {
        synchronized(this) { posted.remove(requestId) }
        NotificationManagerCompat.from(context).cancel(requestId, REQUEST_ID)
    }

    fun clearAll(context: Context) {
        synchronized(this) { posted.clear() }
        val nm = context.getSystemService(NotificationManager::class.java)
        nm.activeNotifications.filter { it.id != SERVICE_ID }.forEach { nm.cancel(it.tag, it.id) }
    }

    private fun requestNotification(context: Context, r: Request): android.app.Notification {
        val project = r.project.ifEmpty { context.getString(R.string.an_agent) }
        val text = when (r.kind) {
            "question" -> r.questions.firstOrNull()?.question.orEmpty()
            else -> r.detail
        }
        val b = NotificationCompat.Builder(context, CHANNEL_REQUESTS)
            .setSmallIcon(R.drawable.ic_notification)
            .setColor(ACCENT)
            .setContentTitle(r.title)
            .setSubText(project)
            .setContentText(text.lineSequence().firstOrNull().orEmpty())
            .setStyle(NotificationCompat.BigTextStyle().bigText(text.take(1200)))
            .setCategory(NotificationCompat.CATEGORY_CALL)
            .setPriority(NotificationCompat.PRIORITY_HIGH)
            .setContentIntent(openApp(context))
            .setOnlyAlertOnce(true)
            .setAutoCancel(r.kind == "notice")
        when (r.kind) {
            "permission" -> {
                b.addAction(0, context.getString(R.string.deny), action(context, r.id, "deny"))
                if (r.canAlways) b.addAction(0, context.getString(R.string.always), action(context, r.id, "always"))
                b.addAction(0, context.getString(R.string.allow), action(context, r.id, "allow"))
            }
            "plan" -> {
                b.addAction(0, context.getString(R.string.keep_planning), action(context, r.id, "keepPlanning"))
                b.addAction(0, context.getString(R.string.approve), action(context, r.id, "allow"))
            }
            "question" -> {
                // One single-choice question with a few options: answer from the notification.
                val q = r.questions.singleOrNull()
                if (q != null && !q.multiSelect && q.options.size in 1..3)
                    for (o in q.options) b.addAction(0, o.label, action(context, r.id, "answer", q.question, o.label))
            }
        }
        return b.build()
    }

    private fun action(context: Context, requestId: String, action: String, question: String? = null, label: String? = null): PendingIntent {
        val intent = Intent(context, ActionReceiver::class.java)
            .setAction("io.github.mobenlamine.lumo.companion.ACT.$requestId.$action.${label.orEmpty()}")
            .putExtra(ActionReceiver.EXTRA_REQUEST, requestId)
            .putExtra(ActionReceiver.EXTRA_ACTION, action)
            .putExtra(ActionReceiver.EXTRA_QUESTION, question)
            .putExtra(ActionReceiver.EXTRA_LABEL, label)
        return PendingIntent.getBroadcast(context, 0, intent, PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT)
    }

    private fun notify(nm: NotificationManagerCompat, tag: String, id: Int, n: android.app.Notification) {
        try {
            nm.notify(tag, id, n)
        } catch (_: SecurityException) {
            // Notifications not allowed: the app still shows everything when opened.
        }
    }
}
