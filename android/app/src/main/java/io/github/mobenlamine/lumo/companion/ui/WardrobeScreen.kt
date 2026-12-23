package io.github.mobenlamine.lumo.companion.ui

import android.widget.Toast
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.foundation.selection.selectable
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.mobenlamine.lumo.companion.Lumo
import io.github.mobenlamine.lumo.companion.R
import io.github.mobenlamine.lumo.companion.Worn
import kotlinx.coroutines.launch
import kotlin.random.Random

internal enum class Rack(val label: Int) { Costumes(R.string.costumes), Heads(R.string.heads), Outfits(R.string.outfits) }

/** Lumo's wardrobe. A tap dresses the computer's Lumo at once, and the one here, and the watch's. */
@Composable
fun WardrobeScreen(computerId: String, computer: String, mood: String, worn: Worn, onBack: () -> Unit) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val failed = stringResource(R.string.dress_failed)
    var rack by rememberSaveable { mutableStateOf(Rack.Costumes) }
    fun dress(head: String? = null, outfit: String? = null) {
        scope.launch { if (!Lumo.dress(computerId, head, outfit)) Toast.makeText(context, failed, Toast.LENGTH_LONG).show() }
    }
    WardrobePage(computer, mood, worn, rack, { rack = it }, onBack, ::dress)
}

@Composable
internal fun WardrobePage(
    computer: String, mood: String, worn: Worn, rack: Rack, onRack: (Rack) -> Unit, onBack: () -> Unit, dress: (String?, String?) -> Unit,
) {
    val choices = when (rack) {
        Rack.Costumes -> Wardrobe.costumes
        Rack.Heads -> Wardrobe.heads
        Rack.Outfits -> Wardrobe.outfits
    }
    LazyVerticalGrid(
        GridCells.Adaptive(104.dp), Modifier.fillMaxSize(), contentPadding = PaddingValues(16.dp),
        horizontalArrangement = Arrangement.spacedBy(10.dp), verticalArrangement = Arrangement.spacedBy(10.dp),
    ) {
        item(span = { GridItemSpan(maxLineSpan) }) { Title(stringResource(R.string.wardrobe), onBack) }
        item(span = { GridItemSpan(maxLineSpan) }) {
            LookCard(Modifier.fillMaxWidth()) {
                Column(Modifier.fillMaxWidth().padding(16.dp), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(10.dp)) {
                    LumoBot(mood, 168.dp, Modifier.padding(top = 14.dp), wear = Wear(worn.worn, worn.outfit))
                    Text(stringResource(R.string.wardrobe_about, computer), color = Palette.dim, fontSize = 13.sp, textAlign = TextAlign.Center)
                    Pills(listOf(
                        stringResource(R.string.surprise) to {
                            fun pick(list: List<Wardrobe.Item>, now: String) = list.filter { it.needs <= worn.finished && it.id != now }.random(Random).id
                            dress(pick(Wardrobe.heads, worn.head), pick(Wardrobe.outfits, worn.outfit))
                        },
                        stringResource(R.string.undress) to { dress("", "") },
                    ))
                }
            }
        }
        item(span = { GridItemSpan(maxLineSpan) }) {
            Choices(Rack.entries.map { stringResource(it.label) }, rack.ordinal) { onRack(Rack.entries[it]) }
        }
        items(choices, key = { rack.name + it.id }) { piece ->
            // The same outfit on the body, to judge a hat; a whole costume shows as it is.
            val shown = when (rack) {
                Rack.Costumes -> Wear(piece.id, piece.id)
                Rack.Heads -> Wear(if (piece.id == Wardrobe.AUTO) "headphones" else piece.id, worn.outfit)
                Rack.Outfits -> Wear(worn.worn, piece.id)
            }
            val on = when (rack) {
                Rack.Costumes -> worn.head == piece.id && worn.outfit == piece.id
                Rack.Heads -> worn.head == piece.id
                Rack.Outfits -> worn.outfit == piece.id
            }
            val left = (piece.needs - worn.finished).coerceAtLeast(0)
            Piece(shown, pieceName(piece.id, rack == Rack.Outfits), on, left) {
                when (rack) {
                    Rack.Costumes -> dress(piece.id, piece.id)
                    Rack.Heads -> dress(piece.id, null)
                    Rack.Outfits -> dress(null, piece.id)
                }
            }
        }
    }
}

@Composable
private fun Piece(wear: Wear, name: String, on: Boolean, left: Int, onPick: () -> Unit) {
    val shape = Palette.skin.inner(16)
    Column(
        Modifier.clip(shape).background(if (on) Palette.accent.copy(alpha = 0.16f) else Palette.card)
            .border(if (on) 2.dp else 1.dp, if (on) Palette.accent else Palette.line, shape)
            .selectable(selected = on, enabled = left == 0, role = Role.RadioButton, onClick = onPick)
            .padding(8.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Box(Modifier.height(84.dp), contentAlignment = Alignment.BottomCenter) {
            LumoStill(76.dp, wear, Modifier.alpha(if (left > 0) 0.35f else 1f))
        }
        Text(
            if (left > 0) stringResource(R.string.sessions_left, left) else name, color = if (left > 0) Palette.dim else Palette.text,
            fontSize = 13.sp, lineHeight = 16.sp, minLines = 2, maxLines = 2, overflow = TextOverflow.Ellipsis, textAlign = TextAlign.Center,
            fontWeight = if (on) FontWeight.Bold else FontWeight.Normal, modifier = Modifier.padding(top = 6.dp).fillMaxWidth(),
        )
    }
}

/** What a piece is called; the heroes keep their names in every language. */
@Composable
fun pieceName(id: String, outfit: Boolean): String = when (id) {
    "goku" -> "Goku"
    "naruto" -> "Naruto"
    "luffy" -> "Luffy"
    "zoro" -> "Zoro"
    "zorowano" -> "Zoro (Wano)"
    else -> stringResource(
        when (id) {
            Wardrobe.AUTO -> R.string.wear_auto
            "" -> R.string.wear_none
            "jellaba" -> R.string.wear_jellaba
            "tarbouche" -> R.string.wear_tarbouche
            "crown" -> R.string.wear_crown
            "lion" -> R.string.wear_lion
            "student" -> R.string.wear_student
            "engineer" -> R.string.wear_engineer
            "military" -> R.string.wear_military
            "headphones" -> R.string.wear_headphones
            "sunglasses" -> R.string.wear_sunglasses
            "wizard" -> R.string.wear_wizard
            "medal" -> R.string.wear_medal
            else -> R.string.wear_astronaut
        }
    )
}
