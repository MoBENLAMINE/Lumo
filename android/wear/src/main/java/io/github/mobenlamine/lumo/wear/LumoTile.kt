package io.github.mobenlamine.lumo.wear

import android.content.Context
import android.graphics.Bitmap
import androidx.compose.ui.graphics.asAndroidBitmap
import androidx.concurrent.futures.CallbackToFutureAdapter
import androidx.wear.protolayout.ActionBuilders
import androidx.wear.protolayout.ColorBuilders.argb
import androidx.wear.protolayout.DimensionBuilders.dp
import androidx.wear.protolayout.DimensionBuilders.expand
import androidx.wear.protolayout.DimensionBuilders.sp
import androidx.wear.protolayout.LayoutElementBuilders
import androidx.wear.protolayout.LayoutElementBuilders.Box
import androidx.wear.protolayout.LayoutElementBuilders.Column
import androidx.wear.protolayout.LayoutElementBuilders.FontStyle
import androidx.wear.protolayout.LayoutElementBuilders.Image
import androidx.wear.protolayout.LayoutElementBuilders.LayoutElement
import androidx.wear.protolayout.LayoutElementBuilders.Spacer
import androidx.wear.protolayout.LayoutElementBuilders.Text
import androidx.wear.protolayout.ModifiersBuilders.Background
import androidx.wear.protolayout.ModifiersBuilders.Clickable
import androidx.wear.protolayout.ModifiersBuilders.Modifiers
import androidx.wear.protolayout.ResourceBuilders
import androidx.wear.protolayout.ResourceBuilders.Resources
import androidx.wear.protolayout.TimelineBuilders.Timeline
import androidx.wear.tiles.RequestBuilders
import androidx.wear.tiles.TileBuilders.Tile
import androidx.wear.tiles.TileService
import com.google.common.util.concurrent.ListenableFuture
import io.github.mobenlamine.lumo.companion.ui.Wear
import io.github.mobenlamine.lumo.companion.ui.lumoPicture
import java.io.ByteArrayOutputStream

/** One swipe from the watch face: Lumo as it is dressed, what waits, and what the agents are doing. A tap opens the app. */
class LumoTile : TileService() {
    override fun onTileRequest(requestParams: RequestBuilders.TileRequest): ListenableFuture<Tile> {
        val state = WatchState.cached(this)
        return now(
            Tile.Builder().setResourcesVersion(looks(state))
                .setTileTimeline(Timeline.fromLayoutElement(page(state)))
                .build()
        )
    }

    /** The picture's name is what it shows, so a new face or new clothes is a new picture. */
    override fun onTileResourcesRequest(requestParams: RequestBuilders.ResourcesRequest): ListenableFuture<Resources> {
        val state = WatchState.cached(this)
        val picture = lumoPicture(PICTURE_PX, mood(state), state?.wear ?: Wear()).asAndroidBitmap()
        val png = ByteArrayOutputStream().also { picture.compress(Bitmap.CompressFormat.PNG, 100, it) }.toByteArray()
        return now(
            Resources.Builder().setVersion(requestParams.version).addIdToImageMapping(
                LUMO,
                ResourceBuilders.ImageResource.Builder().setInlineResource(
                    ResourceBuilders.InlineImageResource.Builder().setData(png).setWidthPx(PICTURE_PX).setHeightPx(PICTURE_PX)
                        .setFormat(ResourceBuilders.IMAGE_FORMAT_UNDEFINED).build()
                ).build()
            ).build()
        )
    }

    private fun mood(state: WatchState?) = if (state?.requests?.isNotEmpty() == true) "alert" else state?.mood ?: "sleeping"

    private fun looks(state: WatchState?) = listOf(mood(state), state?.wear?.head, state?.wear?.outfit).joinToString("|")

    private fun page(state: WatchState?): LayoutElement {
        val look = state?.look ?: io.github.mobenlamine.lumo.companion.Looks.classic.dark.onScreen()
        val waiting = state?.requests?.size ?: 0
        val headline = when {
            state == null -> getString(R.string.open_phone)
            !state.paired -> getString(R.string.not_paired)
            !state.online -> getString(R.string.offline)
            waiting > 0 -> resources.getQuantityString(R.plurals.waiting, waiting, waiting)
            state.working > 0 -> resources.getQuantityString(R.plurals.working, state.working, state.working)
            else -> getString(R.string.all_quiet)
        }
        val busy = state?.sessions?.firstOrNull { it.status == "working" }
        val doing = state?.requests?.firstOrNull()?.title ?: busy?.let { s ->
            s.project + if (s.tasks.isEmpty()) "" else " · ${s.done}/${s.tasks.size}"
        }
        val column = Column.Builder().setHorizontalAlignment(LayoutElementBuilders.HORIZONTAL_ALIGN_CENTER)
            .addContent(Image.Builder().setResourceId(LUMO).setWidth(dp(68f)).setHeight(dp(68f)).build())
            .addContent(gap(6f))
            .addContent(line(headline, 15f, if (waiting > 0) look.warn else look.text, 2))
        if (doing != null) column.addContent(gap(2f)).addContent(line(doing, 13f, look.dim, 1))
        if (state != null && state.fiveHour >= 0) column.addContent(gap(6f)).addContent(line(getString(R.string.usage, state.fiveHour.toInt()), 12f, look.dim, 1))
        return Box.Builder().setWidth(expand()).setHeight(expand())
            .setModifiers(
                Modifiers.Builder()
                    .setBackground(Background.Builder().setColor(argb(look.bg.toInt())).build())
                    .setClickable(Clickable.Builder().setId("open").setOnClick(open(this)).build())
                    .build()
            )
            .addContent(column.setWidth(dp(150f)).build())
            .build()
    }

    private fun gap(height: Float) = Spacer.Builder().setHeight(dp(height)).build()

    private fun line(text: String, size: Float, color: Long, lines: Int) = Text.Builder().setText(text).setMaxLines(lines)
        .setOverflow(LayoutElementBuilders.TEXT_OVERFLOW_ELLIPSIZE_END)
        .setFontStyle(FontStyle.Builder().setSize(sp(size)).setColor(argb(color.toInt())).build())
        .build()

    private fun open(context: Context) = ActionBuilders.LaunchAction.Builder().setAndroidActivity(
        ActionBuilders.AndroidActivity.Builder().setPackageName(context.packageName).setClassName(WatchActivity::class.java.name).build()
    ).build()

    private fun <T : Any> now(value: T): ListenableFuture<T> = CallbackToFutureAdapter.getFuture { it.set(value); "tile" }

    private companion object {
        const val LUMO = "lumo"
        const val PICTURE_PX = 180
    }
}
