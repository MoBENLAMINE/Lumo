package io.github.mobenlamine.lumo.companion

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.drawable.ColorDrawable
import android.os.Build
import android.os.Bundle
import androidx.activity.SystemBarStyle
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.biometric.BiometricManager
import androidx.biometric.BiometricManager.Authenticators.BIOMETRIC_WEAK
import androidx.biometric.BiometricManager.Authenticators.DEVICE_CREDENTIAL
import androidx.biometric.BiometricPrompt
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.graphics.toArgb
import androidx.core.content.ContextCompat
import androidx.fragment.app.FragmentActivity
import androidx.lifecycle.lifecycleScope
import com.journeyapps.barcodescanner.ScanContract
import com.journeyapps.barcodescanner.ScanOptions
import io.github.mobenlamine.lumo.companion.ui.LocalGuard
import io.github.mobenlamine.lumo.companion.ui.LumoScreen
import io.github.mobenlamine.lumo.companion.ui.LumoTheme
import io.github.mobenlamine.lumo.companion.ui.PairActions
import io.github.mobenlamine.lumo.companion.ui.Palette
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.launch

class MainActivity : FragmentActivity() {
    private var pairing by mutableStateOf(false)
    private var pairError by mutableStateOf<String?>(null)
    /** Set while the pairing screen is open to add another computer. */
    private var adding by mutableStateOf(false)

    private val scanner = registerForActivityResult(ScanContract()) { result ->
        result.contents?.let(::pairWith)
    }
    private val askNotifications = registerForActivityResult(ActivityResultContracts.RequestPermission()) {}

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            LumoTheme(onDark = ::dress) {
                CompositionLocalProvider(LocalGuard provides ::confirm) {
                    LumoScreen(
                        PairActions(
                            scan = ::scan, pairLink = ::pairWith, busy = pairing, error = pairError,
                            adding = adding, setAdding = { adding = it; pairError = null },
                        )
                    )
                }
            }
        }
        if (savedInstanceState == null) handle(intent)
    }

    /** The bars' icons and the window follow the app's theme, not only the phone's. */
    private fun dress(dark: Boolean) {
        enableEdgeToEdge(
            SystemBarStyle.auto(Color.TRANSPARENT, Color.TRANSPARENT) { dark },
            SystemBarStyle.auto(Color.argb(0xE6, 0xFF, 0xFF, 0xFF), Color.argb(0x80, 0x1B, 0x1B, 0x1B)) { dark },
        )
        window.setBackgroundDrawable(ColorDrawable(Palette.night.toArgb()))
    }

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        handle(intent)
    }

    override fun onStart() {
        super.onStart()
        Lumo.inFront = true
        Lumo.acquire()
        CompanionService.start(this)
    }

    override fun onStop() {
        Lumo.inFront = false
        Lumo.release()
        // Whatever still waits on you gets its notification now.
        Notifier.catchUp(this)
        super.onStop()
    }

    /** A lumo://pair link opened from the camera app or a browser, or a notification for one computer. */
    private fun handle(intent: Intent?) {
        intent?.getStringExtra(EXTRA_COMPUTER)?.let { id -> if (Lumo.computer(id) != null) Lumo.selected.value = id }
        // The "Scan a code" shortcut on the app icon.
        if (intent?.action == ACTION_SCAN) {
            if (Lumo.computers.value.isNotEmpty()) adding = true
            scan()
            return
        }
        val data = intent?.data ?: return
        if (data.scheme == "lumo") pairWith(data.toString())
    }

    /**
     * Your fingerprint, face or screen lock before a risky Allow. A phone with no
     * screen lock has nothing to check, so it goes through.
     */
    private suspend fun confirm(title: String): Boolean {
        val authenticators = BIOMETRIC_WEAK or DEVICE_CREDENTIAL
        if (BiometricManager.from(this).canAuthenticate(authenticators) != BiometricManager.BIOMETRIC_SUCCESS) return true
        val result = CompletableDeferred<Boolean>()
        val prompt = BiometricPrompt(
            this, ContextCompat.getMainExecutor(this),
            object : BiometricPrompt.AuthenticationCallback() {
                override fun onAuthenticationSucceeded(r: BiometricPrompt.AuthenticationResult) { result.complete(true) }
                override fun onAuthenticationError(code: Int, message: CharSequence) { result.complete(false) }
            },
        )
        prompt.authenticate(
            BiometricPrompt.PromptInfo.Builder()
                .setTitle(getString(R.string.confirm_title))
                .setSubtitle(title)
                .setAllowedAuthenticators(authenticators)
                .build()
        )
        return result.await()
    }

    private fun scan() {
        pairError = null
        scanner.launch(
            ScanOptions()
                .setDesiredBarcodeFormats(ScanOptions.QR_CODE)
                .setPrompt(getString(R.string.scan_prompt))
                .setBeepEnabled(false)
                .setOrientationLocked(false)
        )
    }

    private fun pairWith(link: String) {
        val parsed = Pairing.parse(link)
        if (parsed == null) {
            pairError = getString(R.string.not_a_code)
            return
        }
        pairing = true
        pairError = null
        lifecycleScope.launch {
            Lumo.hello(parsed)
                .onSuccess {
                    adding = false
                    CompanionService.start(this@MainActivity)
                    if (Build.VERSION.SDK_INT >= 33 &&
                        ContextCompat.checkSelfPermission(this@MainActivity, Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
                    ) askNotifications.launch(Manifest.permission.POST_NOTIFICATIONS)
                }
                .onFailure {
                    pairError = getString(
                        when (it) {
                            is RejectedException -> R.string.pair_refused
                            is OutdatedException -> R.string.pair_outdated
                            else -> R.string.pair_unreachable
                        },
                        parsed.name,
                    )
                }
            pairing = false
        }
    }

    companion object {
        const val EXTRA_COMPUTER = "computer"
        const val ACTION_SCAN = "io.github.mobenlamine.lumo.companion.SCAN"
    }
}
