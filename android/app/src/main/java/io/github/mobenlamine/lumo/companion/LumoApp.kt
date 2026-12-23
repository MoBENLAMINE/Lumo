package io.github.mobenlamine.lumo.companion

import android.app.Application
import android.content.res.Configuration
import kotlinx.coroutines.flow.drop

class LumoApp : Application() {
    override fun onCreate() {
        super.onCreate()
        Prefs.init(this)
        History.init(this)
        Notifier.createChannels(this)
        Lumo.init(this)
        // The widget wears the theme chosen in Settings.
        Lumo.launch { Prefs.theme.drop(1).collect { LumoWidget.update(this@LumoApp, Summary.now(this@LumoApp)) } }
    }

    // Light or dark, for the widget before Android 12.
    override fun onConfigurationChanged(newConfig: Configuration) {
        super.onConfigurationChanged(newConfig)
        LumoWidget.update(this, Summary.now(this))
    }
}
