package io.github.mobenlamine.lumo.companion

import android.app.Activity
import android.app.AlertDialog
import android.content.ContentResolver
import android.content.Intent
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.provider.OpenableColumns
import android.widget.Toast
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.util.Base64

/** "Share to Lumo": a text, a link or a file lands on the computer's shelf. */
class ShareActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val computers = Lumo.computers.value
        when {
            savedInstanceState != null || intent?.action != Intent.ACTION_SEND -> finish()
            computers.isEmpty() -> {
                Toast.makeText(this, R.string.widget_unpaired, Toast.LENGTH_LONG).show()
                finish()
            }
            computers.size == 1 -> send(computers[0])
            else -> AlertDialog.Builder(this)
                .setTitle(R.string.share_to)
                .setItems(computers.map { it.name }.toTypedArray()) { _, i -> send(computers[i]) }
                .setOnCancelListener { finish() }
                .show()
        }
    }

    // The activity stays until the file is read: the right to read it ends with it.
    private fun send(computer: Computer) {
        Toast.makeText(this, getString(R.string.share_sending, computer.name), Toast.LENGTH_SHORT).show()
        Lumo.launch {
            val message = try {
                val what = withContext(Dispatchers.IO) { runCatching { read() }.getOrNull() }
                when {
                    what == null -> getString(R.string.share_unreadable)
                    Lumo.share(computer.id, what) -> getString(R.string.share_done, computer.name)
                    else -> getString(R.string.share_failed, computer.name)
                }
            } finally {
                finish()
            }
            Toast.makeText(applicationContext, message, Toast.LENGTH_LONG).show()
        }
    }

    /** What was shared, as Lumo takes it; null when it can't be read or is too big. */
    private fun read(): JSONObject? {
        val uri = if (Build.VERSION.SDK_INT >= 33) intent.getParcelableExtra(Intent.EXTRA_STREAM, Uri::class.java)
        else @Suppress("DEPRECATION") intent.getParcelableExtra(Intent.EXTRA_STREAM)
        if (uri == null) {
            val text = intent.getCharSequenceExtra(Intent.EXTRA_TEXT)?.toString()?.trim().orEmpty()
            return if (text.isEmpty()) null else JSONObject().put("text", text)
        }
        // Another app hands over a content: address. A file: one could point inside Lumo itself.
        if (uri.scheme != ContentResolver.SCHEME_CONTENT) return null
        var name = contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME), null, null, null)
            ?.use { if (it.moveToFirst()) it.getString(0) else null } ?: "phone"
        var bytes = contentResolver.openInputStream(uri)?.use { input ->
            val out = ByteArrayOutputStream()
            val buffer = ByteArray(64 * 1024)
            while (out.size() <= MAX_READ) {
                val n = input.read(buffer)
                if (n < 0) break
                out.write(buffer, 0, n)
            }
            out.toByteArray()
        } ?: return null
        if (bytes.size > MAX_READ) return null
        if (bytes.size > MAX_SENT) {
            // A big photo goes smaller; any other big file doesn't go.
            bytes = shrink(bytes) ?: return null
            name = name.substringBeforeLast('.') + ".jpg"
        }
        return JSONObject().put("name", name).put("data", Base64.getEncoder().encodeToString(bytes))
    }

    private fun shrink(photo: ByteArray): ByteArray? {
        val size = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeByteArray(photo, 0, photo.size, size)
        if (size.outWidth <= 0) return null
        var sample = 1
        while (maxOf(size.outWidth, size.outHeight) / sample > 4096) sample *= 2
        val bitmap = BitmapFactory.decodeByteArray(photo, 0, photo.size, BitmapFactory.Options().apply { inSampleSize = sample }) ?: return null
        val out = ByteArrayOutputStream()
        bitmap.compress(Bitmap.CompressFormat.JPEG, 85, out)
        return out.toByteArray().takeIf { it.size <= MAX_SENT }
    }

    private companion object {
        const val MAX_SENT = 6_000_000 // the computer takes 8 MB, and base64 adds a third
        const val MAX_READ = 40_000_000
    }
}
