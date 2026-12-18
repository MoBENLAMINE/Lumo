package io.github.mobenlamine.lumo.companion

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.core.content.ContextCompat
import androidx.lifecycle.lifecycleScope
import com.journeyapps.barcodescanner.ScanContract
import com.journeyapps.barcodescanner.ScanOptions
import io.github.mobenlamine.lumo.companion.ui.LumoScreen
import io.github.mobenlamine.lumo.companion.ui.LumoTheme
import io.github.mobenlamine.lumo.companion.ui.PairActions
import kotlinx.coroutines.launch

class MainActivity : ComponentActivity() {
    private var pairing by mutableStateOf(false)
    private var pairError by mutableStateOf<String?>(null)

    private val scanner = registerForActivityResult(ScanContract()) { result ->
        result.contents?.let(::pairWith)
    }
    private val askNotifications = registerForActivityResult(ActivityResultContracts.RequestPermission()) {}

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            LumoTheme {
                LumoScreen(PairActions(scan = ::scan, pairLink = ::pairWith, busy = pairing, error = pairError))
            }
        }
        if (savedInstanceState == null) handle(intent)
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

    /** A lumo://pair link opened from the camera app or a browser. */
    private fun handle(intent: Intent?) {
        val data = intent?.data ?: return
        if (data.scheme == "lumo") pairWith(data.toString())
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
                    CompanionService.start(this@MainActivity)
                    if (Build.VERSION.SDK_INT >= 33 &&
                        ContextCompat.checkSelfPermission(this@MainActivity, Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
                    ) askNotifications.launch(Manifest.permission.POST_NOTIFICATIONS)
                }
                .onFailure {
                    pairError = getString(if (it is RejectedException) R.string.pair_refused else R.string.pair_unreachable, parsed.name)
                }
            pairing = false
        }
    }
}
