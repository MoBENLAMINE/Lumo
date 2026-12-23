package io.github.mobenlamine.lumo.companion

import android.app.Application
import android.content.res.Configuration
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.flow.drop

class LumoApp : Application() {
    override fun onCreate() {
        super.onCreate()
        Prefs.init(this)
        History.init(this)
        Notifier.createChannels(this)
        Lumo.init(this)
        // The computer on the screen lends its theme.
        Lumo.launch { Lumo.selected.collect { id -> Lumo.computer(id)?.state?.value?.let { Prefs.setComputerLook(it.look) } } }
        // The widget wears the theme chosen in Settings, and the watch too.
        Lumo.launch {
            combine(Prefs.theme, Prefs.look, Prefs.computerLook) { theme, look, computer -> Triple(theme, look, computer) }.drop(1).collect {
                Surfaces.refresh(this@LumoApp)
                LumoWidget.update(this@LumoApp, Summary.now(this@LumoApp))
            }
        }
    }

    // Light or dark, for the widget before Android 12.
    override fun onConfigurationChanged(newConfig: Configuration) {
        super.onConfigurationChanged(newConfig)
        LumoWidget.update(this, Summary.now(this))
    }
}
