package io.github.mobenlamine.lumo.companion

import android.app.Service
import android.content.Context
import android.content.Intent
import android.content.pm.ServiceInfo
import android.net.ConnectivityManager
import android.net.Network
import android.os.Build
import android.os.IBinder
import androidx.core.app.NotificationCompat
import androidx.core.app.NotificationManagerCompat
import androidx.core.app.ServiceCompat
import androidx.core.content.ContextCompat
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay

/**
 * Keeps the connections to Lumo while the app is in the background, so requests
 * reach the phone as notifications the moment an agent asks.
 */
class CompanionService : Service() {
    private var watch: Job? = null
    private var network: ConnectivityManager.NetworkCallback? = null

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onCreate() {
        super.onCreate()
        ServiceCompat.startForeground(
            this, Notifier.SERVICE_ID, status(),
            if (Build.VERSION.SDK_INT >= 34) ServiceInfo.FOREGROUND_SERVICE_TYPE_SPECIAL_USE else 0,
        )
        Lumo.acquire()
        // From the Wi-Fi to mobile data and back: reach the computer again at once, not at the next attempt.
        val net = object : ConnectivityManager.NetworkCallback() {
            private var last: Network? = null
            override fun onAvailable(network: Network) {
                val moved = last != null && last != network
                last = network
                if (moved) Lumo.launch { Lumo.reconnect() } else Lumo.launch { Lumo.retry() }
            }
        }
        runCatching {
            getSystemService(ConnectivityManager::class.java).registerDefaultNetworkCallback(net)
            network = net
        }
        // The ongoing notification says how things are, refreshed every few seconds at most.
        watch = Lumo.launch {
            var last = ""
            while (true) {
                if (Lumo.computers.value.isEmpty()) {
                    stopSelf()
                    return@launch
                }
                Notifier.live(this@CompanionService)
                val n = status()
                val key = n.extras.getCharSequence("android.text").toString() + n.extras.getCharSequence("android.title")
                if (key != last) {
                    last = key
                    try {
                        NotificationManagerCompat.from(this@CompanionService).notify(Notifier.SERVICE_ID, n)
                    } catch (_: SecurityException) {
                    }
                }
                delay(3_000)
            }
        }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int = START_STICKY

    override fun onDestroy() {
        watch?.cancel()
        network?.let { runCatching { getSystemService(ConnectivityManager::class.java).unregisterNetworkCallback(it) } }
        Notifier.endLive(this)
        Lumo.release()
        super.onDestroy()
    }

    private fun status(): android.app.Notification {
        val s = Summary.now(this)
        return NotificationCompat.Builder(this, Notifier.CHANNEL_SERVICE)
            .setSmallIcon(R.drawable.ic_notification)
            .setColor(0xFFD97757.toInt())
            .setContentTitle(getString(R.string.status_title, s.computers))
            .setContentText(s.text)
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
            if (Lumo.computers.value.isEmpty() || !wanted(context)) return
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
