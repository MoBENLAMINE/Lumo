package io.github.mobenlamine.lumo.wear

import android.app.PendingIntent
import android.content.Intent
import android.graphics.drawable.Icon
import androidx.wear.watchface.complications.data.ComplicationData
import androidx.wear.watchface.complications.data.ComplicationType
import androidx.wear.watchface.complications.data.LongTextComplicationData
import androidx.wear.watchface.complications.data.MonochromaticImage
import androidx.wear.watchface.complications.data.MonochromaticImageComplicationData
import androidx.wear.watchface.complications.data.PlainComplicationText
import androidx.wear.watchface.complications.data.RangedValueComplicationData
import androidx.wear.watchface.complications.data.ShortTextComplicationData
import androidx.wear.watchface.complications.datasource.ComplicationRequest
import androidx.wear.watchface.complications.datasource.SuspendingComplicationDataSourceService

/** Lumo on the watch face: how many requests wait on you, and a tap opens them. */
class LumoComplication : SuspendingComplicationDataSourceService() {
    override fun getPreviewData(type: ComplicationType): ComplicationData? = data(type, 2)

    override suspend fun onComplicationRequest(request: ComplicationRequest): ComplicationData? {
        val state = WatchState.cached(this)
        return data(request.complicationType, state?.requests?.size ?: 0, state)
    }

    private fun data(type: ComplicationType, waiting: Int, state: WatchState? = null): ComplicationData? {
        val icon = MonochromaticImage.Builder(Icon.createWithResource(this, R.drawable.ic_notification)).build()
        val description = PlainComplicationText.Builder(
            if (waiting > 0) resources.getQuantityString(R.plurals.waiting, waiting, waiting) else getString(R.string.all_quiet)
        ).build()
        val tap = PendingIntent.getActivity(
            this, 0, Intent(this, WatchActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK), PendingIntent.FLAG_IMMUTABLE,
        )
        return when (type) {
            ComplicationType.SHORT_TEXT -> ShortTextComplicationData.Builder(
                PlainComplicationText.Builder(if (waiting > 0) waiting.toString() else "✓").build(), description,
            ).setMonochromaticImage(icon).setTapAction(tap).build()
            // The wide ones have room for what is going on.
            ComplicationType.LONG_TEXT -> LongTextComplicationData.Builder(
                PlainComplicationText.Builder(
                    if (waiting > 0) resources.getQuantityString(R.plurals.waiting, waiting, waiting)
                    else state?.headline?.ifBlank { null } ?: getString(R.string.all_quiet)
                ).build(), description,
            ).setMonochromaticImage(icon).setTapAction(tap).build()
            ComplicationType.MONOCHROMATIC_IMAGE -> MonochromaticImageComplicationData.Builder(icon, description).setTapAction(tap).build()
            else -> null
        }
    }
}

/** Claude's plan on the watch face: how much of the five hours is used. */
class PlanComplication : SuspendingComplicationDataSourceService() {
    override fun getPreviewData(type: ComplicationType): ComplicationData? = data(type, 42.0)

    override suspend fun onComplicationRequest(request: ComplicationRequest): ComplicationData? =
        data(request.complicationType, WatchState.cached(this)?.fiveHour ?: -1.0)

    private fun data(type: ComplicationType, used: Double): ComplicationData? {
        val icon = MonochromaticImage.Builder(Icon.createWithResource(this, R.drawable.ic_notification)).build()
        val text = PlainComplicationText.Builder(if (used < 0) "–" else "${used.toInt()}%").build()
        val description = PlainComplicationText.Builder(if (used < 0) getString(R.string.usage_label) else getString(R.string.usage, used.toInt())).build()
        val tap = PendingIntent.getActivity(
            this, 0, Intent(this, WatchActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK), PendingIntent.FLAG_IMMUTABLE,
        )
        return when (type) {
            ComplicationType.RANGED_VALUE -> RangedValueComplicationData.Builder(used.coerceIn(0.0, 100.0).toFloat(), 0f, 100f, description)
                .setText(text).setMonochromaticImage(icon).setTapAction(tap).build()
            ComplicationType.SHORT_TEXT -> ShortTextComplicationData.Builder(text, description).setMonochromaticImage(icon).setTapAction(tap).build()
            else -> null
        }
    }
}
