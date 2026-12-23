package io.github.mobenlamine.lumo.wear

import android.content.ComponentName
import androidx.wear.watchface.complications.datasource.ComplicationDataSourceUpdateRequester
import androidx.wear.tiles.TileService
import com.google.android.gms.wearable.DataEvent
import com.google.android.gms.wearable.DataEventBuffer
import com.google.android.gms.wearable.DataMapItem
import com.google.android.gms.wearable.WearableListenerService

/** The phone shared new state: keep it, and tell the watch face and the tile. */
class WatchListener : WearableListenerService() {
    override fun onDataChanged(events: DataEventBuffer) {
        for (e in events) {
            if (e.type != DataEvent.TYPE_CHANGED || e.dataItem.uri.path != WatchState.STATE_PATH) continue
            val json = DataMapItem.fromDataItem(e.dataItem).dataMap.getString("json") ?: continue
            WatchState.cache(this, json)
        }
        for (face in listOf(LumoComplication::class.java, PlanComplication::class.java))
            ComplicationDataSourceUpdateRequester.create(this, ComponentName(this, face)).requestUpdateAll()
        TileService.getUpdater(this).requestUpdate(LumoTile::class.java)
    }
}
