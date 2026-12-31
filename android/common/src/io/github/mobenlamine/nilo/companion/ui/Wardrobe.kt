package io.github.mobenlamine.nilo.companion.ui

import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.PathEffect
import androidx.compose.ui.graphics.PathFillType
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.drawscope.scale
import androidx.compose.ui.graphics.vector.PathParser

/** What Nilo wears: the computer's names for a head and an outfit, "" for nothing. */
data class Wear(val head: String = "", val outfit: String = "")

/** Every Nilo under it wears this, unless told otherwise. */
val LocalWear = staticCompositionLocalOf { Wear() }

/** The computer's wardrobe (qml/Ui.qml, keep the two in step), in its order. */
object Wardrobe {
    /** One thing to wear. [needs]: earned, after that many finished sessions. */
    data class Item(val id: String, val needs: Int = 0)

    /** Headphones while music plays. */
    const val AUTO = "auto"

    val heads = listOf(
        Item(AUTO), Item(""), Item("ninja"), Item("pirate"), Item("duelist"), Item("samurai"), Item("boxer"), Item("jellaba"),
        Item("tarbouche"), Item("crown"), Item("lion"), Item("student"), Item("engineer"), Item("military"),
        Item("headphones"), Item("sunglasses"), Item("wizard", 50), Item("astronaut", 150),
    )
    val outfits = listOf(
        Item(""), Item("ninja"), Item("pirate"), Item("duelist"), Item("samurai"), Item("boxer"), Item("jellaba"),
        Item("military"), Item("medal", 10), Item("astronaut", 150),
    )
    /** The ones that make a whole costume: a head and an outfit that go together. */
    val costumes = heads.filter { h -> h.id.isNotEmpty() && outfits.any { it.id == h.id } }
}

/** One shape, in the 100 × 100 square Nilo's body fills. Colours are ARGB, 0 for none; [to] is the fill at the bottom (or the right, [across]). */
internal class Cloth(
    d: String, val fill: Long, val to: Long = 0, val across: Boolean = false,
    val stroke: Long = 0, val width: Float = 0f, val alpha: Float = 1f, dash: Float = 0f,
) {
    val path: Path = PathParser().parsePathString(d).toPath().apply { fillType = PathFillType.EvenOdd }
    private val brush: Brush? = if (to == 0L) null else path.getBounds().let { b ->
        val colors = listOf(Color(fill), Color(to))
        if (across) Brush.horizontalGradient(colors, b.left, b.right) else Brush.verticalGradient(colors, b.top, b.bottom)
    }
    private val pen = if (stroke == 0L) null else Stroke(
        width, cap = if (dash > 0) StrokeCap.Butt else StrokeCap.Round, join = StrokeJoin.Round,
        pathEffect = if (dash > 0) PathEffect.dashPathEffect(floatArrayOf(dash, dash)) else null,
    )

    fun draw(scope: DrawScope) = with(scope) {
        if (brush != null) drawPath(path, brush, alpha) else if (fill != 0L) drawPath(path, Color(fill), alpha)
        if (pen != null) drawPath(path, Color(stroke), alpha, pen)
    }
}

/** How an outfit dresses the nubs: the sleeve, its cuff, and a cloth around the right one. */
internal class Arm(val sleeve: Long, val cuff: Long, val band: Long)

/** …and the legs: trousers down to [to], their hem, the shoes ([low], or boots). */
internal class Leg(val cloth: Long, val to: Float, val hem: Long, val shoe: Long, val sole: Long, val low: Boolean)

/** A head or an outfit, in three layers: behind the body, on it under the screen, and over everything. */
internal class Piece(
    val back: List<Cloth> = emptyList(), val body: List<Cloth> = emptyList(), val front: List<Cloth> = emptyList(),
    val arm: Arm? = null, val leg: Leg? = null,
) {
    private val all = back + body + front
    /** How far it goes above Nilo's square, and past its sides. */
    val above = all.maxOfOrNull { -it.path.getBounds().top }?.coerceAtLeast(0f) ?: 0f
    val beside = all.maxOfOrNull { c -> c.path.getBounds().let { maxOf(-it.left, it.right - 100f) } }?.coerceAtLeast(0f) ?: 0f
}

internal fun DrawScope.clothes(list: List<Cloth>, u: Float) {
    if (list.isNotEmpty()) scale(u, u, Offset.Zero) { for (c in list) c.draw(this) }
}

/** The clothes of a nub whose left edge is at [x]. */
internal fun DrawScope.sleeve(arm: Arm, x: Float, right: Boolean, u: Float) {
    fun box(c: Long, l: Float, t: Float, w: Float, h: Float, r: Float) =
        drawRoundRect(Color(c), Offset(l * u, t * u), Size(w * u, h * u), CornerRadius(r * u))
    if (arm.sleeve != 0L) box(arm.sleeve, x - 1, 49f, 15f, 16f, 5f)
    if (arm.cuff != 0L) box(arm.cuff, if (right) x + 9.8f else x - 1.2f, 48.8f, 5.4f, 16.4f, 2.2f)
    if (right && arm.band != 0L) {
        box(arm.band, x + 5, 52.2f, 10.4f, 6.6f, 1.6f)
        rotate(-32f, Offset((x + 15.2f) * u, 60.75f * u)) { box(arm.band, x + 13.5f, 57f, 3.4f, 7.5f, 1f) }
    }
}

/** The clothes of a leg whose left edge is at [x]. */
internal fun DrawScope.trousers(leg: Leg, x: Float, u: Float) {
    fun box(c: Long, l: Float, t: Float, w: Float, h: Float, r: Float) {
        if (c != 0L) drawRoundRect(Color(c), Offset((x + l) * u, t * u), Size(w * u, h * u), CornerRadius(r * u))
    }
    box(leg.cloth, -0.8f, 79f, 10.6f, 1 + 17 * leg.to, 2.2f)
    box(leg.hem, -1.6f, 79 + 16 * leg.to, 12.2f, 3.4f, 1.6f)
    box(leg.shoe, -1.2f, if (leg.low) 92.5f else 89.5f, 11.4f, if (leg.low) 5f else 8f, 2.6f)
    box(leg.sole, -1.4f, 95.4f, 11.8f, 2.2f, 1.1f)
}
