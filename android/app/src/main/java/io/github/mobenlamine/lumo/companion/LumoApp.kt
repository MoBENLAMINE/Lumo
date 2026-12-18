package io.github.mobenlamine.lumo.companion

import android.app.Application

class LumoApp : Application() {
    override fun onCreate() {
        super.onCreate()
        Notifier.createChannels(this)
        Lumo.init(this)
    }
}
