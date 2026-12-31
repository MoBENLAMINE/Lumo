package io.github.mobenlamine.nilo.companion.ui

import android.content.Context
import android.provider.Settings
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.test.core.app.ApplicationProvider
import androidx.test.ext.junit.runners.AndroidJUnit4
import com.github.takahirom.roborazzi.captureRoboImage
import io.github.mobenlamine.nilo.companion.Desk
import io.github.mobenlamine.nilo.companion.Looks
import io.github.mobenlamine.nilo.companion.NiloState
import io.github.mobenlamine.nilo.companion.Option
import io.github.mobenlamine.nilo.companion.Prefs
import io.github.mobenlamine.nilo.companion.Question
import io.github.mobenlamine.nilo.companion.Request
import io.github.mobenlamine.nilo.companion.Recap
import io.github.mobenlamine.nilo.companion.Session
import org.json.JSONObject
import org.junit.After
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode

/**
 * Draws the app's cards in both themes, so a change that breaks a screen shows up
 * in CI (the pictures are kept as the Nilo-android-screens artifact).
 */
@RunWith(AndroidJUnit4::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [34], qualifiers = "w400dp-h1000dp-xhdpi")
class ScreenshotTest {
    private val now = 1_766_000_000_000L

    private fun request(kind: String, tool: String, title: String, detail: String, questions: List<Question> = emptyList()) = Request(
        id = kind, sessionId = "s", agent = "claude", agentColor = "#D97757", project = "nilo", kind = kind, tool = tool,
        title = title, detail = detail, questions = questions, canAlways = kind != "question", createdAt = now,
    )

    private val permission = request("permission", "Bash", "Run a command", "$ git push --force origin main")
    private val plan = request(
        "plan", "ExitPlanMode", "Approve the plan",
        "## Plan\n1. Add **encryption** to `Companion.cpp`\n2. Seal every answer\n- Tests for both sides\n\n```kotlin\nval box = Crypto.seal(key, body)\n```",
    )
    private val question = request(
        "question", "AskUserQuestion", "Claude asks", "",
        listOf(Question("Which database?", "Storage", false, listOf(Option("SQLite", "One file"), Option("Postgres", "A server")))),
    )
    private val session = Session(
        id = "s", agent = "claude", agentName = "Claude Code", agentColor = "#D97757", project = "nilo", cwd = "/home/me/nilo",
        status = "done", activity = "Finished: 14 tests pass", prompt = "Encrypt the phone link", lastMessage = "", added = 120,
        removed = 14, tools = 9, model = "opus", startedAt = now - 600_000, updatedAt = now - 30_000, url = "", steps = emptyList(),
        diffs = emptyList(),
    )

    @Composable
    private fun Gallery() {
        NiloTheme {
            Surface(color = Palette.night) {
                Column(Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
                    RequestCard("pc", permission, computer = "desk")
                    RequestCard("pc", plan)
                    RequestCard("pc", question)
                    SessionRow(session, now) {}
                }
            }
        }
    }

    /** Animations off, as in the phone's accessibility settings: a loop that never ends would hold the picture. */
    @Before
    fun still() {
        val app = ApplicationProvider.getApplicationContext<Context>()
        Settings.Global.putFloat(app.contentResolver, Settings.Global.ANIMATOR_DURATION_SCALE, 0f)
    }

    @After
    fun reset() {
        Prefs.setTheme(Prefs.Theme.System)
        Prefs.setLook(Prefs.LIKE_COMPUTER)
    }

    /** One picture per theme: its page, its cards and its bar, dark then light. */
    @Test
    @Config(sdk = [34], qualifiers = "w840dp-h1000dp-xhdpi")
    fun themes() {
        for (look in Looks.all) {
            Prefs.setLook(look.id)
            Prefs.setTheme(Prefs.Theme.Dark)
            captureRoboImage("build/outputs/roborazzi/cards_${look.id}.png") { Gallery() }
            captureRoboImage("build/outputs/roborazzi/theme_${look.id}.png") {
                Row {
                    for (dark in listOf(true, false)) Box(Modifier.weight(1f)) {
                        val side = look.side(dark)
                        Page(Skin(side, fonts = fontsOf(side, "en")))
                    }
                }
            }
        }
    }

    @Composable
    private fun Page(skin: Skin) = LookFrame(skin, Modifier) {
        Column {
            Column(Modifier.weight(1f).padding(16.dp), verticalArrangement = Arrangement.spacedBy(skin.gap)) {
                LookHeader(skin = skin) { text, _ -> Text("desk", color = text, fontFamily = skin.fonts.head) }
                LookHero("working", false, skin.info, listOf(skin.info, skin.good), skin) { ink -> Text("Running the tests", color = ink.text) }
                for (status in listOf("waiting", "working", "done")) LookCard(Modifier.fillMaxWidth(), status, skin = skin) {
                    Text(status, color = skin.text, fontFamily = skin.fonts.body, modifier = Modifier.padding(16.dp))
                }
            }
            LookNav(listOf("Agents", "Computer", "History", "Settings"), 0, skin) {}
        }
    }

    @Test
    fun dark() {
        Prefs.setTheme(Prefs.Theme.Dark)
        captureRoboImage("build/outputs/roborazzi/cards_dark.png") { Gallery() }
    }

    @Test
    fun light() {
        Prefs.setTheme(Prefs.Theme.Light)
        captureRoboImage("build/outputs/roborazzi/cards_light.png") { Gallery() }
    }

    @Test
    @Config(sdk = [34], qualifiers = "w400dp-h1000dp-night-xhdpi")
    fun systemFollowsThePhone() {
        captureRoboImage("build/outputs/roborazzi/cards_system_night.png") { Gallery() }
        assertTrue(Palette.dark)
    }

    @Test
    fun markdown() {
        captureRoboImage("build/outputs/roborazzi/markdown.png") {
            NiloTheme {
                Surface(color = Palette.night) {
                    MarkdownText(
                        "# Done\nI **encrypted** the link and added `Crypto.kt`.\n\n- 14 tests pass\n- CI is green\n> Next: the widget",
                        Modifier.padding(16.dp),
                    )
                }
            }
        }
    }

    private val worn = """{"wear": {"head": "pirate", "worn": "pirate", "outfit": "pirate", "finished": 14}}"""

    @Test
    fun wardrobe() {
        val wear = NiloState.parse(JSONObject(worn)).wear!!
        captureRoboImage("build/outputs/roborazzi/page_wardrobe.png") {
            NiloTheme { WardrobePage("desk", "happy", wear, Rack.Costumes, {}, {}) { _, _ -> } }
        }
    }

    @Test
    @Config(sdk = [34], qualifiers = "w400dp-h2200dp-xhdpi")
    fun remote() {
        val desk = Desk.parse(JSONObject(
            """{"music": {"available": true, "playing": true, "title": "Ya Rayah", "artist": "Dahmane El Harrachi", "length": 240000, "position": 81000, "canSeek": true},
                "sound": {"has": true, "volume": 64}, "screen": {"has": true, "brightness": 70}, "power": {"has": true, "percent": 81},
                "system": {"cpu": 34, "memory": 61, "uptime": "3 h"}, "notes": [{"text": "Buy tea", "at": 1}]}""",
        ))
        captureRoboImage("build/outputs/roborazzi/page_remote.png") {
            NiloTheme {
                Surface(color = Palette.night) {
                    DeskPage("desk", NiloState.parse(JSONObject(worn)), desk, null, { _, _ -> }, {}, {}, {}) { Recap(34, 12, 220, 81, 1200, 340, listOf("nilo" to 180), emptyList()) }
                }
            }
        }
    }
}
