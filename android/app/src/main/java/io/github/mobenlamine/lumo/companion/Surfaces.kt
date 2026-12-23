package io.github.mobenlamine.lumo.companion

import android.app.PendingIntent
import android.appwidget.AppWidgetManager
import android.appwidget.AppWidgetProvider
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.res.ColorStateList
import android.content.res.Configuration
import android.graphics.drawable.Icon
import android.os.Build
import android.service.quicksettings.Tile
import android.service.quicksettings.TileService
import android.view.View
import android.widget.RemoteViews

/** How things are, in one line, for the ongoing notification, the widget and the tile. */
object Summary {
    data class Now(
        val computers: String,
        val text: String,
        val waiting: Int,
        val working: Int,
        val online: Boolean,
        val headline: String,
        /** A plain permission the widget can answer: nothing risky, nothing that needs your fingerprint. */
        val computerId: String? = null,
        val requestId: String? = null,
    )

    fun now(context: Context): Now {
        val all = Lumo.computers.value
        val states = all.mapNotNull { it.state.value }
        val waiting = states.sumOf { it.requests.size }
        val working = states.sumOf { s -> s.sessions.count { it.status == "working" } }
        val online = all.any { it.link.value == Link.Online }
        val r = context.resources
        val text = when {
            all.isEmpty() -> context.getString(R.string.widget_unpaired)
            waiting > 0 -> r.getQuantityString(R.plurals.status_waiting, waiting, waiting)
            all.any { it.link.value == Link.Outdated } -> context.getString(R.string.link_outdated)
            !online -> context.getString(R.string.link_offline)
            working > 0 -> r.getQuantityString(R.plurals.status_working, working, working)
            else -> context.getString(R.string.status_quiet)
        }
        val headline = all.firstNotNullOfOrNull { c ->
            c.state.value?.requests?.firstOrNull()?.let { "${c.name} · ${it.title}" }
        } ?: states.firstNotNullOfOrNull { s -> s.headline.takeIf { it.isNotBlank() } }.orEmpty()
        // Only the request the headline names can be answered, so the buttons never mean another one.
        val first = all.firstNotNullOfOrNull { c -> c.state.value?.requests?.firstOrNull()?.let { c.id to it } }
            ?.takeIf { (_, r) -> r.kind == "permission" && !Risk.isRisky(r) && !Prefs.needsBiometric(r) }
        val detail = first?.second?.detail?.lineSequence()?.firstOrNull()?.takeIf { it.isNotBlank() }
        return Now(
            all.joinToString(", ") { it.name }.ifEmpty { "Lumo" }, text, waiting, working, online,
            if (detail != null) "$headline: $detail" else headline, first?.first, first?.second?.id,
        )
    }
}

/** Keeps the home-screen widget and the Quick Settings tile in step with Lumo. */
object Surfaces {
    private var last: Summary.Now? = null

    fun refresh(context: Context) {
        WearBridge.publish(context)
        val now = Summary.now(context)
        synchronized(this) {
            if (now == last) return
            last = now
        }
        LumoWidget.update(context, now)
        runCatching { TileService.requestListeningState(context, ComponentName(context, LumoTile::class.java)) }
    }
}

/** A small card on the home screen: Lumo, and what waits on you. */
class LumoWidget : AppWidgetProvider() {
    override fun onUpdate(context: Context, manager: AppWidgetManager, ids: IntArray) {
        update(context, Summary.now(context))
    }

    companion object {
        fun update(context: Context, now: Summary.Now) {
            val manager = AppWidgetManager.getInstance(context)
            val ids = manager.getAppWidgetIds(ComponentName(context, LumoWidget::class.java))
            if (ids.isEmpty()) return
            val look = Prefs.wornLook()
            val light = look.light.onScreen()
            val dark = look.dark.onScreen()
            val views = RemoteViews(context.packageName, R.layout.widget).apply {
                setTextViewText(R.id.widget_title, now.computers)
                setTextViewText(R.id.widget_text, now.text)
                setTextViewText(R.id.widget_headline, now.headline)
                setInt(
                    R.id.widget_root, "setBackgroundResource",
                    when (Prefs.theme.value) {
                        Prefs.Theme.System -> R.drawable.widget_background
                        Prefs.Theme.Light -> R.drawable.widget_background_light
                        Prefs.Theme.Dark -> R.drawable.widget_background_dark
                    },
                )
                // The theme's card colour over the rounded one; before Android 12 the card stays plain, white or night.
                if (Build.VERSION.SDK_INT >= 31) {
                    val (day, night) = when (Prefs.theme.value) {
                        Prefs.Theme.System -> light.card to dark.card
                        Prefs.Theme.Light -> light.card to light.card
                        Prefs.Theme.Dark -> dark.card to dark.card
                    }
                    setColorStateList(R.id.widget_root, "setBackgroundTintList", ColorStateList.valueOf(day.toInt()), ColorStateList.valueOf(night.toInt()))
                }
                ink(context, R.id.widget_title, light.text, dark.text)
                ink(context, R.id.widget_headline, light.dim, dark.dim)
                when {
                    now.waiting > 0 -> ink(context, R.id.widget_text, light.warn, dark.warn)
                    !now.online -> ink(context, R.id.widget_text, light.bad, dark.bad)
                    else -> ink(context, R.id.widget_text, light.dim, dark.dim)
                }
                setOnClickPendingIntent(R.id.widget_root, Notifier.openApp(context))
                val computer = now.computerId
                val request = now.requestId
                val answers = if (computer != null && request != null) View.VISIBLE else View.GONE
                setViewVisibility(R.id.widget_deny, answers)
                setViewVisibility(R.id.widget_allow, answers)
                if (computer != null && request != null) {
                    setOnClickPendingIntent(R.id.widget_deny, Notifier.action(context, computer, request, "deny"))
                    setOnClickPendingIntent(R.id.widget_allow, Notifier.action(context, computer, request, "allow"))
                }
            }
            manager.updateAppWidget(ids, views)
        }

        /** A text's colour in the app's theme; with System, the home screen picks it (Android 12+). */
        private fun RemoteViews.ink(context: Context, id: Int, light: Long, dark: Long) {
            val theme = Prefs.theme.value
            if (theme == Prefs.Theme.System && Build.VERSION.SDK_INT >= 31) {
                setColorInt(id, "setTextColor", light.toInt(), dark.toInt())
                return
            }
            val night = context.resources.configuration.uiMode and Configuration.UI_MODE_NIGHT_MASK == Configuration.UI_MODE_NIGHT_YES
            setTextColor(id, (if (theme == Prefs.Theme.Dark || theme == Prefs.Theme.System && night) dark else light).toInt())
        }
    }
}

/** A Quick Settings tile: lit while something waits on you; a tap opens Lumo. */
class LumoTile : TileService() {
    override fun onStartListening() {
        super.onStartListening()
        val tile = qsTile ?: return
        val now = Summary.now(this)
        tile.state = when {
            now.waiting > 0 -> Tile.STATE_ACTIVE
            now.online -> Tile.STATE_INACTIVE
            else -> Tile.STATE_UNAVAILABLE
        }
        tile.label = getString(R.string.app_name)
        if (Build.VERSION.SDK_INT >= 29) tile.subtitle = now.text
        tile.contentDescription = now.text
        tile.icon = Icon.createWithResource(this, R.drawable.ic_notification)
        tile.updateTile()
    }

    override fun onClick() {
        super.onClick()
        val intent = Intent(this, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_SINGLE_TOP)
        if (Build.VERSION.SDK_INT >= 34) {
            startActivityAndCollapse(PendingIntent.getActivity(this, 0, intent, PendingIntent.FLAG_IMMUTABLE))
        } else {
            @Suppress("DEPRECATION")
            startActivityAndCollapse(intent)
        }
    }
}
