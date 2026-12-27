package cz.garon.musicgenerator.update

import android.annotation.SuppressLint
import android.content.Context
import android.content.Intent
import android.content.pm.PackageInfo
import android.content.pm.PackageManager
import android.os.Build
import android.provider.Settings
import android.util.Log
import androidx.core.content.FileProvider
import androidx.core.net.toUri
import cz.garon.musicgenerator.BuildConfig
import cz.garon.musicgenerator.update.Release.Companion.hex
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.ensureActive
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch
import java.io.File
import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL
import java.security.MessageDigest

sealed interface Update {
    data object Unknown : Update
    data object Asking : Update
    data object Newest : Update
    data class Available(val release: Release) : Update
    data class Loading(val release: Release, val progress: Float) : Update
    data class Ready(val release: Release, val file: File) : Update
    data class Failed(val trouble: Trouble, val release: Release?) : Update
}

/**
 * New versions, only when the listener asks. This is the one place in the app that uses the internet.
 * The package is installed by Android itself, after the listener has agreed there.
 */
class Updater private constructor(private val context: Context) {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private val folder = File(context.cacheDir, "update")
    private val _state = MutableStateFlow<Update>(Update.Unknown)
    val state: StateFlow<Update> = _state
    private var job: Job? = null

    init {
        scope.launch { if (_state.value == Update.Unknown) folder.deleteRecursively() }      // left from the last update
    }

    fun check() = work(null) {
        _state.value = Update.Asking
        val text = open(Release.LATEST) { c -> c.inputStream.use { String(it.readNBytesUpTo(64 * 1024)) } }
        val release = Release.parse(text)
        _state.value = if (release.code > installed().code) Update.Available(release) else Update.Newest
    }

    fun download(release: Release) = work(release) {
        _state.value = Update.Loading(release, 0f)
        folder.mkdirs()
        if (folder.usableSpace < release.size * 2 + 50_000_000) throw UpdateException(Trouble.NoSpace, "${folder.usableSpace} bytes free")
        val file = File(folder, "MusicGenerator.apk")
        open(release.url) { c ->
            var shown = 0
            c.inputStream.use { from ->
                file.outputStream().use { to ->
                    release.copy(from, to) { p ->
                        job?.ensureActive()
                        if ((p * 200).toInt() > shown) {
                            shown = (p * 200).toInt()
                            _state.value = Update.Loading(release, p)
                        }
                    }
                }
            }
        }
        release.check(installed(), inside(file))
        _state.value = Update.Ready(release, file)
    }

    fun cancel() {
        val r = (_state.value as? Update.Loading)?.release
        job?.cancel()
        _state.value = if (r != null) Update.Available(r) else Update.Unknown
    }

    /** Whether the listener has allowed this app to hand packages over to the installer. */
    fun allowed(): Boolean = context.packageManager.canRequestPackageInstalls()

    fun permission() = Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, "package:${context.packageName}".toUri())

    /** The system installer; it shows what is being installed and asks. */
    fun installer(ready: Update.Ready): Intent = Intent(Intent.ACTION_VIEW)
        .setDataAndType(FileProvider.getUriForFile(context, "${context.packageName}.update", ready.file), "application/vnd.android.package-archive")
        .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)

    fun failed(trouble: Trouble) {
        _state.value = Update.Failed(trouble, (_state.value as? Update.Ready)?.release)
    }

    private fun work(release: Release?, what: suspend () -> Unit) {
        if (job?.isActive == true) return
        job = scope.launch {
            try {
                what()
            } catch (e: CancellationException) {
                throw e
            } catch (e: UpdateException) {
                Log.w(TAG, "${e.trouble}: ${e.message}")
                _state.value = Update.Failed(e.trouble, release)
            } catch (e: IOException) {
                Log.w(TAG, "no connection", e)
                _state.value = Update.Failed(Trouble.Offline, release)
            } finally {
                if (_state.value !is Update.Ready) folder.deleteRecursively()
            }
        }
    }

    private fun <T> open(address: String, use: (HttpURLConnection) -> T): T {
        val c = URL(address).openConnection() as HttpURLConnection
        try {
            c.connectTimeout = 15_000
            c.readTimeout = 20_000
            c.useCaches = false
            c.setRequestProperty("User-Agent", "MusicGenerator/${BuildConfig.VERSION_NAME}")
            if (c.responseCode != 200) throw UpdateException(Trouble.Server, "HTTP ${c.responseCode}")
            if (c.url.protocol != "https") throw UpdateException(Trouble.Server, "not encrypted")
            return use(c)
        } finally {
            c.disconnect()
        }
    }

    private fun java.io.InputStream.readNBytesUpTo(limit: Int): ByteArray {
        val b = ByteArray(limit)
        var n = 0
        while (n < limit) {
            val k = read(b, n, limit - n)
            if (k < 0) break
            n += k
        }
        return b.copyOf(n)
    }

    private fun installed() = read(context.packageManager.getPackageInfo(context.packageName, flags()))

    private fun inside(file: File) = read(
        context.packageManager.getPackageArchiveInfo(file.path, flags()) ?: throw UpdateException(Trouble.Damaged, "not a package"),
    )

    @Suppress("DEPRECATION")
    @SuppressLint("PackageManagerGetSignatures")        // the only way before Android 9
    private fun flags() = if (Build.VERSION.SDK_INT >= 28) PackageManager.GET_SIGNING_CERTIFICATES else PackageManager.GET_SIGNATURES

    @Suppress("DEPRECATION")
    private fun read(info: PackageInfo): Package {
        val signers = if (Build.VERSION.SDK_INT >= 28) info.signingInfo?.apkContentsSigners else info.signatures
        val one = signers?.singleOrNull() ?: throw UpdateException(Trouble.WrongSignature, "${signers?.size ?: 0} signatures")
        val code = if (Build.VERSION.SDK_INT >= 28) info.longVersionCode else info.versionCode.toLong()
        return Package(info.packageName, code, MessageDigest.getInstance("SHA-256").apply { update(one.toByteArray()) }.hex())
    }

    companion object {
        private const val TAG = "Updater"

        @SuppressLint("StaticFieldLeak")
        @Volatile private var instance: Updater? = null

        fun get(context: Context): Updater = instance ?: synchronized(this) { instance ?: Updater(context.applicationContext).also { instance = it } }
    }
}
