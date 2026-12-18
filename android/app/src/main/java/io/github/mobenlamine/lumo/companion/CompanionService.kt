package io.github.mobenlamine.lumo.companion

import android.app.Service
import android.content.Context
import android.content.Intent
import android.content.pm.ServiceInfo
import android.os.Build
import android.os.IBinder
import androidx.core.app.NotificationCompat
import androidx.core.app.ServiceCompat
import androidx.core.content.ContextCompat
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.combine

/**
 * Keeps the connection to Lumo while the app is in the background, so requests
 * reach the phone as notifications the moment an agent asks.
 */
class CompanionService : Service() {
    private var watch: Job? = null

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onCreate() {
        super.onCreate()
        ServiceCompat.startForeground(
            this, Notifier.SERVICE_ID, status(Link.Connecting, null),
            if (Build.VERSION.SDK_INT >= 34) ServiceInfo.FOREGROUND_SERVICE_TYPE_SPECIAL_USE else 0,
        )
        Lumo.acquire()
        watch = Lumo.launch {
            combine(Lumo.link, Lumo.state) { link, state -> link to state }.collect { (link, state) ->
                if (Lumo.pairing.value == null) {
                    stopSelf()
                } else {
                    androidx.core.app.NotificationManagerCompat.from(this@CompanionService).let {
                        try {
                            it.notify(Notifier.SERVICE_ID, status(link, state))
                        } catch (_: SecurityException) {
                        }
                    }
                }
            }
        }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int = START_STICKY

    override fun onDestroy() {
        watch?.cancel()
        Lumo.release()
        super.onDestroy()
    }

    private fun status(link: Link, state: LumoState?): android.app.Notification {
        val name = Lumo.pairing.value?.name ?: getString(R.string.app_name)
        val text = when (link) {
            Link.Online -> {
                val waiting = state?.requests?.size ?: 0
                val working = state?.sessions?.count { it.status == "working" } ?: 0
                when {
                    waiting > 0 -> resources.getQuantityString(R.plurals.status_waiting, waiting, waiting)
                    working > 0 -> resources.getQuantityString(R.plurals.status_working, working, working)
                    else -> getString(R.string.status_quiet)
                }
            }
            Link.Rejected -> getString(R.string.link_rejected)
            Link.Offline -> getString(R.string.link_offline)
            else -> getString(R.string.link_connecting)
        }
        return NotificationCompat.Builder(this, Notifier.CHANNEL_SERVICE)
            .setSmallIcon(R.drawable.ic_notification)
            .setColor(0xFFD97757.toInt())
            .setContentTitle(getString(R.string.status_title, name))
            .setContentText(text)
            .setOngoing(true)
            .setSilent(true)
            .setContentIntent(Notifier.openApp(this))
            .build()
    }

    companion object {
        private const val PREFS = "settings"

        fun wanted(context: Context): Boolean =
            context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).getBoolean("background", true)

        fun setWanted(context: Context, on: Boolean) {
            context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit().putBoolean("background", on).apply()
            if (on) start(context) else stop(context)
        }

        fun start(context: Context) {
            if (Lumo.pairing.value == null || !wanted(context)) return
            try {
                ContextCompat.startForegroundService(context, Intent(context, CompanionService::class.java))
            } catch (_: Exception) {
                // Not allowed from the background right now: the next time the app opens.
            }
        }

        fun stop(context: Context) {
            context.stopService(Intent(context, CompanionService::class.java))
        }
    }
}
