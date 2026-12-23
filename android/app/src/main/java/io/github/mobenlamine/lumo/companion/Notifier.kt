package io.github.mobenlamine.lumo.companion

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.ContentResolver
import android.content.Context
import android.content.Intent
import android.graphics.Color
import android.media.AudioAttributes
import android.net.Uri
import android.os.Build
import android.os.Bundle
import androidx.core.app.NotificationCompat
import androidx.core.app.NotificationManagerCompat
import androidx.core.app.RemoteInput

/**
 * Notifications: one per waiting request (with its answers as buttons, and a
 * reply field for plans), finished sessions, and plan usage running high.
 * Each kind has its own sound and vibration.
 */
object Notifier {
    const val CHANNEL_REQUESTS = "requests.v2"
    const val CHANNEL_SESSIONS = "sessions.v2"
    const val CHANNEL_USAGE = "usage"
    const val CHANNEL_SERVICE = "service"
    const val CHANNEL_LIVE = "live"
    const val SERVICE_ID = 1
    private const val REQUEST_ID = 2
    private const val SESSION_ID = 3
    private const val USAGE_ID = 4
    private const val LIVE_ID = 5
    private const val ACCENT = 0xFFD97757.toInt()
    const val KEY_FEEDBACK = "feedback"

    private val posted = mutableSetOf<String>() // "<computer>:<request>"

    private fun sound(context: Context, name: String): Uri =
        Uri.parse("${ContentResolver.SCHEME_ANDROID_RESOURCE}://${context.packageName}/raw/$name")

    private val alertAudio = AudioAttributes.Builder()
        .setUsage(AudioAttributes.USAGE_NOTIFICATION)
        .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
        .build()

    fun createChannels(context: Context) {
        val nm = context.getSystemService(NotificationManager::class.java)
        // The first version's channels, replaced by these (a channel's sound can't change).
        listOf("requests", "sessions").forEach { nm.deleteNotificationChannel(it) }
        nm.createNotificationChannel(
            NotificationChannel(CHANNEL_REQUESTS, context.getString(R.string.channel_requests), NotificationManager.IMPORTANCE_HIGH).apply {
                description = context.getString(R.string.channel_requests_about)
                enableLights(true)
                lightColor = Color.rgb(0xD9, 0x77, 0x57)
                enableVibration(true)
                vibrationPattern = longArrayOf(0, 90, 70, 90, 70, 160)
                setSound(sound(context, "lumo_needs"), alertAudio)
            }
        )
        nm.createNotificationChannel(
            NotificationChannel(CHANNEL_SESSIONS, context.getString(R.string.channel_sessions), NotificationManager.IMPORTANCE_DEFAULT).apply {
                description = context.getString(R.string.channel_sessions_about)
                enableVibration(true)
                vibrationPattern = longArrayOf(0, 60, 120, 60)
                setSound(sound(context, "lumo_done"), alertAudio)
            }
        )
        nm.createNotificationChannel(
            NotificationChannel(CHANNEL_USAGE, context.getString(R.string.channel_usage), NotificationManager.IMPORTANCE_DEFAULT).apply {
                description = context.getString(R.string.channel_usage_about)
                setSound(sound(context, "lumo_usage"), alertAudio)
            }
        )
        nm.createNotificationChannel(
            NotificationChannel(CHANNEL_SERVICE, context.getString(R.string.channel_service), NotificationManager.IMPORTANCE_MIN).apply {
                description = context.getString(R.string.channel_service_about)
                setShowBadge(false)
            }
        )
        // Silent, but not "minimal": Android 16 only promotes a Live Update from a channel above that.
        nm.createNotificationChannel(
            NotificationChannel(CHANNEL_LIVE, context.getString(R.string.channel_live), NotificationManager.IMPORTANCE_LOW).apply {
                description = context.getString(R.string.channel_live_about)
                setShowBadge(false)
            }
        )
    }

    /** What the agents do now, in the status bar and on the lock screen while they work (Android 16's Live Updates). */
    fun live(context: Context) {
        val nm = NotificationManagerCompat.from(context)
        val working = Lumo.computers.value.flatMap { c -> c.state.value?.sessions.orEmpty().filter { it.status == "working" }.map { c to it } }
        if (!hasLive || !Prefs.live.value || working.isEmpty()) {
            nm.cancel(LIVE_ID)
            return
        }
        val (computer, first) = working.maxBy { (_, s) -> s.updatedAt }
        val count = context.resources.getQuantityString(R.plurals.status_working, working.size, working.size)
        val n = NotificationCompat.Builder(context, CHANNEL_LIVE)
            .setSmallIcon(R.drawable.ic_notification)
            .setColor(ACCENT)
            .setContentTitle(first.project.ifEmpty { first.agentName })
            .setContentText(first.activity.ifEmpty { count })
            .setSubText(if (working.size > 1) count else null)
            .setOngoing(true)
            .setSilent(true)
            .setOnlyAlertOnce(true)
            .setShowWhen(false)
            .setContentIntent(openApp(context, computer.id))
            // Notification.EXTRA_REQUEST_PROMOTED_ONGOING and EXTRA_SHORT_CRITICAL_TEXT, new in Android 16.
            .addExtras(Bundle().apply {
                putBoolean("android.requestPromotedOngoing", true)
                putString("android.shortCriticalText", context.getString(R.string.live_chip, working.size))
            })
            .build()
        try {
            nm.notify(LIVE_ID, n)
        } catch (_: SecurityException) {
        }
    }

    val hasLive: Boolean get() = Build.VERSION.SDK_INT >= 36

    fun endLive(context: Context) = NotificationManagerCompat.from(context).cancel(LIVE_ID)

    fun openApp(context: Context, computerId: String? = null): PendingIntent = PendingIntent.getActivity(
        context, computerId?.hashCode() ?: 0,
        Intent(context, MainActivity::class.java)
            .addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP or Intent.FLAG_ACTIVITY_CLEAR_TOP)
            .putExtra(MainActivity.EXTRA_COMPUTER, computerId),
        PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT,
    )

    @Synchronized
    fun update(context: Context, computer: Computer, previous: LumoState?, state: LumoState, inFront: Boolean) {
        val nm = NotificationManagerCompat.from(context)
        val prefix = computer.id + ":"
        val ids = state.requests.map { prefix + it.id }.toSet()
        // Answered on the computer, or gone: the notification goes too.
        for (key in posted.filter { it.startsWith(prefix) && it !in ids }) {
            nm.cancel(key, REQUEST_ID)
            posted.remove(key)
        }
        usage(context, nm, computer, previous, state)
        // You are at the computer and asked to be left alone then: once you leave, what still waits notifies.
        if (inFront || (Prefs.onlyAway.value && !state.away)) return
        val muted = Prefs.muted.value
        val many = Lumo.computers.value.size > 1
        for (r in state.requests) if (prefix + r.id !in posted && r.project !in muted) {
            notify(nm, prefix + r.id, REQUEST_ID, requestNotification(context, computer, r, many))
            posted.add(prefix + r.id)
        }
        if (previous == null || !Prefs.finishedAlerts.value) return
        val before = previous.sessions.associateBy { it.id }
        for (s in state.sessions) {
            val was = before[s.id]?.status ?: continue
            if (was == s.status || (s.status != "done" && s.status != "error") || s.project in muted) continue
            val title = context.getString(if (s.status == "done") R.string.notif_done else R.string.notif_failed, s.project.ifEmpty { s.agentName })
            val text = Markdown.plain(s.lastMessage.ifEmpty { s.prompt })
            notify(
                nm, prefix + s.id, SESSION_ID,
                NotificationCompat.Builder(context, CHANNEL_SESSIONS)
                    .setSmallIcon(R.drawable.ic_notification)
                    .setColor(ACCENT)
                    .setContentTitle(title)
                    .setContentText(text.lineSequence().firstOrNull().orEmpty())
                    .setStyle(NotificationCompat.BigTextStyle().bigText(text.take(800)))
                    .setSubText(if (many) computer.name else null)
                    .setContentIntent(openApp(context, computer.id))
                    .setAutoCancel(true)
                    .setSilent(Prefs.isQuiet())
                    .apply { if (s.canTell) addAction(replyAction(context, computer.id, s.id)) }
                    .build(),
            )
        }
    }

    /** What to do next, typed or said in the notification (a watch offers its microphone). */
    private fun replyAction(context: Context, computerId: String, sessionId: String): NotificationCompat.Action =
        NotificationCompat.Action.Builder(
            0, context.getString(R.string.reply), action(context, computerId, sessionId, "prompt", mutable = true),
        ).addRemoteInput(RemoteInput.Builder(KEY_FEEDBACK).setLabel(context.getString(R.string.reply_hint)).build())
            .setAllowGeneratedReplies(false)
            .build()

    /** The reply went out, or it didn't: then the notification comes back so you can try again. */
    fun replied(context: Context, computerId: String, sessionId: String, ok: Boolean) {
        val tag = "$computerId:$sessionId"
        val nm = context.getSystemService(NotificationManager::class.java)
        if (ok) nm.cancel(tag, SESSION_ID)
        else nm.activeNotifications.firstOrNull { it.tag == tag && it.id == SESSION_ID }?.let {
            notify(NotificationManagerCompat.from(context), tag, SESSION_ID, it.notification)
        }
    }

    /** The 5-hour or weekly window crossed 80 % or 95 %. */
    private fun usage(context: Context, nm: NotificationManagerCompat, computer: Computer, previous: LumoState?, state: LumoState) {
        if (!Prefs.usageAlerts.value || previous == null || !state.usage.has || !previous.usage.has) return
        val windows = listOf(
            Triple(R.string.five_hours, previous.usage.fiveHour, state.usage.fiveHour),
            Triple(R.string.seven_days, previous.usage.sevenDay, state.usage.sevenDay),
        )
        for ((label, before, now) in windows) {
            val threshold = listOf(95.0, 80.0).firstOrNull { before < it && now >= it } ?: continue
            notify(
                nm, computer.id + ":usage", USAGE_ID,
                NotificationCompat.Builder(context, CHANNEL_USAGE)
                    .setSmallIcon(R.drawable.ic_notification)
                    .setColor(ACCENT)
                    .setContentTitle(context.getString(R.string.usage_alert_title, threshold.toInt()))
                    .setContentText(context.getString(R.string.usage_alert_text, context.getString(label), now.toInt()))
                    .setContentIntent(openApp(context, computer.id))
                    .setAutoCancel(true)
                    .setSilent(Prefs.isQuiet())
                    .build(),
            )
            return
        }
    }

    /** The screen went away: requests waiting since then get their notification now. */
    fun catchUp(context: Context) {
        for (c in Lumo.computers.value) c.state.value?.let { update(context, c, null, it, inFront = false) }
    }

    fun cancelRequest(context: Context, computerId: String, requestId: String) {
        val key = "$computerId:$requestId"
        synchronized(this) { posted.remove(key) }
        NotificationManagerCompat.from(context).cancel(key, REQUEST_ID)
    }

    fun clearComputer(context: Context, computerId: String) {
        synchronized(this) { posted.removeAll { it.startsWith("$computerId:") } }
        val nm = context.getSystemService(NotificationManager::class.java)
        nm.activeNotifications.filter { it.tag?.startsWith("$computerId:") == true }.forEach { nm.cancel(it.tag, it.id) }
    }

    private fun requestNotification(context: Context, computer: Computer, r: Request, many: Boolean): Notification {
        val project = r.project.ifEmpty { context.getString(R.string.an_agent) }
        val text = when (r.kind) {
            "question" -> r.questions.firstOrNull()?.question.orEmpty()
            "plan" -> Markdown.plain(r.detail)
            else -> r.detail
        }
        val b = NotificationCompat.Builder(context, CHANNEL_REQUESTS)
            .setSmallIcon(R.drawable.ic_notification)
            .setColor(ACCENT)
            .setContentTitle(r.title)
            .setSubText(if (many) "$project · ${computer.name}" else project)
            .setContentText(text.lineSequence().firstOrNull().orEmpty())
            .setStyle(NotificationCompat.BigTextStyle().bigText(text.take(1200)))
            .setCategory(NotificationCompat.CATEGORY_CALL)
            .setPriority(NotificationCompat.PRIORITY_HIGH)
            .setContentIntent(openApp(context, computer.id))
            .setOnlyAlertOnce(true)
            .setSilent(Prefs.isQuiet())
            .setAutoCancel(r.kind == "notice")
        // Allowing a guarded request takes your fingerprint, in the app: the notification doesn't allow it.
        val guarded = Prefs.needsBiometric(r)
        when (r.kind) {
            "permission" -> {
                b.addAction(0, context.getString(R.string.deny), action(context, computer.id, r.id, "deny"))
                if (guarded) {
                    b.addAction(0, context.getString(R.string.open_to_allow), openApp(context, computer.id))
                } else {
                    if (r.canAlways) b.addAction(0, context.getString(R.string.always), action(context, computer.id, r.id, "always"))
                    b.addAction(0, context.getString(R.string.allow), action(context, computer.id, r.id, "allow"))
                }
            }
            "plan" -> {
                // Type what should change right in the notification.
                val reply = NotificationCompat.Action.Builder(
                    0, context.getString(R.string.keep_planning), action(context, computer.id, r.id, "keepPlanning", mutable = true),
                ).addRemoteInput(RemoteInput.Builder(KEY_FEEDBACK).setLabel(context.getString(R.string.plan_feedback)).build())
                    .setAllowGeneratedReplies(false)
                    .build()
                b.addAction(reply)
                if (guarded) b.addAction(0, context.getString(R.string.open_to_allow), openApp(context, computer.id))
                else b.addAction(0, context.getString(R.string.approve), action(context, computer.id, r.id, "allow"))
            }
            "question" -> {
                // One single-choice question with a few options: answer from the notification.
                val q = r.questions.singleOrNull()
                if (q != null && !q.multiSelect && q.options.size in 1..3)
                    for (o in q.options) b.addAction(0, o.label, action(context, computer.id, r.id, "answer", q.question, o.label))
            }
        }
        return b.build()
    }

    fun action(
        context: Context, computerId: String, requestId: String, action: String,
        question: String? = null, label: String? = null, mutable: Boolean = false,
    ): PendingIntent {
        val intent = Intent(context, ActionReceiver::class.java)
            .setAction("io.github.mobenlamine.lumo.companion.ACT.$computerId.$requestId.$action.${label.orEmpty()}")
            .putExtra(ActionReceiver.EXTRA_COMPUTER, computerId)
            .putExtra(ActionReceiver.EXTRA_REQUEST, requestId)
            .putExtra(ActionReceiver.EXTRA_ACTION, action)
            .putExtra(ActionReceiver.EXTRA_QUESTION, question)
            .putExtra(ActionReceiver.EXTRA_LABEL, label)
        // A reply field needs a mutable intent: the system writes the text into it.
        val flags = PendingIntent.FLAG_UPDATE_CURRENT or (if (mutable) PendingIntent.FLAG_MUTABLE else PendingIntent.FLAG_IMMUTABLE)
        return PendingIntent.getBroadcast(context, 0, intent, flags)
    }

    private fun notify(nm: NotificationManagerCompat, tag: String, id: Int, n: Notification) {
        try {
            nm.notify(tag, id, n)
        } catch (_: SecurityException) {
            // Notifications not allowed: the app still shows everything when opened.
        }
    }
}
