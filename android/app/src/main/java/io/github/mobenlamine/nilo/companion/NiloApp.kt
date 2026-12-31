package io.github.mobenlamine.nilo.companion

import android.app.Application
import android.content.res.Configuration
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.flow.drop

class NiloApp : Application() {
    override fun onCreate() {
        super.onCreate()
        Prefs.init(this)
        History.init(this)
        Notifier.createChannels(this)
        Nilo.init(this)
        // The computer on the screen lends its theme.
        Nilo.launch { Nilo.selected.collect { id -> Nilo.computer(id)?.state?.value?.let { Prefs.setComputerLook(it.look) } } }
        // The widget wears the theme chosen in Settings, and the watch too.
        Nilo.launch {
            combine(Prefs.theme, Prefs.look, Prefs.computerLook) { theme, look, computer -> Triple(theme, look, computer) }.drop(1).collect {
                Surfaces.refresh(this@NiloApp)
                NiloWidget.update(this@NiloApp, Summary.now(this@NiloApp))
            }
        }
    }

    // Light or dark, for the widget before Android 12.
    override fun onConfigurationChanged(newConfig: Configuration) {
        super.onConfigurationChanged(newConfig)
        NiloWidget.update(this, Summary.now(this))
    }
}
