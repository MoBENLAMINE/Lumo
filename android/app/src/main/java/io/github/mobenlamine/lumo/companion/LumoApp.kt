package io.github.mobenlamine.lumo.companion

import android.app.Application

class LumoApp : Application() {
    override fun onCreate() {
        super.onCreate()
        Prefs.init(this)
        History.init(this)
        Notifier.createChannels(this)
        Lumo.init(this)
    }
}
