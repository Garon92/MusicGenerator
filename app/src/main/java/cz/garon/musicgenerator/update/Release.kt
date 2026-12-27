package cz.garon.musicgenerator.update

import org.json.JSONObject
import java.io.IOException
import java.io.InputStream
import java.io.OutputStream
import java.security.MessageDigest

/** Why an update cannot go on; the screen has a sentence for each. */
enum class Trouble { Offline, Server, Damaged, WrongApp, WrongSignature, NoSpace, Install }

class UpdateException(val trouble: Trouble, message: String) : IOException(message)

/** An app package: the one that is installed, or one that has been downloaded. */
data class Package(val id: String, val code: Long, val certificate: String)

/**
 * The newest version as the file version.json next to it on GitHub describes it. Nothing in it is trusted
 * further than needed: the address is put together here and the package itself is checked after the download.
 */
data class Release(val name: String, val code: Long, val size: Long, val sha256: String, val changes: List<String>) {
    /** As the listener sees it: the number after the name grows with every version. */
    val title get() = "$name ($code)"
    val url get() = "$SITE/releases/download/v$name-$code/MusicGenerator.apk"

    /** The downloaded package has to be this very version of this very app, signed by the same key. */
    fun check(installed: Package, downloaded: Package) {
        if (downloaded.id != installed.id) throw UpdateException(Trouble.WrongApp, "package ${downloaded.id}")
        if (downloaded.certificate != installed.certificate) throw UpdateException(Trouble.WrongSignature, "signed by another key")
        if (downloaded.code != code || code <= installed.code) throw UpdateException(Trouble.Damaged, "version ${downloaded.code}, expected $code")
    }

    /** Copies the package and refuses it unless every byte is what was promised. */
    fun copy(from: InputStream, to: OutputStream, progress: (Float) -> Unit) {
        val digest = MessageDigest.getInstance("SHA-256")
        val block = ByteArray(64 * 1024)
        var done = 0L
        while (true) {
            val n = from.read(block)
            if (n < 0) break
            done += n
            if (done > size) throw UpdateException(Trouble.Damaged, "longer than $size")
            to.write(block, 0, n)
            digest.update(block, 0, n)
            progress(done.toFloat() / size)
        }
        if (done != size || digest.hex() != sha256) throw UpdateException(Trouble.Damaged, "$done of $size bytes")
    }

    companion object {
        const val SITE = "https://github.com/Garon92/MusicGenerator"
        const val LATEST = "$SITE/releases/latest/download/version.json"
        const val LIMIT = 200L * 1024 * 1024
        private val NAME = Regex("\\d{1,4}(\\.\\d{1,4}){1,3}")
        private val HASH = Regex("[0-9a-f]{64}")

        fun parse(text: String): Release {
            val r = runCatching {
                val o = JSONObject(text)
                val changes = o.optJSONArray("changes")
                Release(
                    o.getString("name"), o.getLong("code"), o.getLong("size"), o.getString("sha256").lowercase(),
                    (0 until (changes?.length() ?: 0)).map { changes!!.optString(it).trim().take(200) }.filter { it.isNotEmpty() }.take(6),
                )
            }.getOrElse { throw UpdateException(Trouble.Server, "unreadable version.json") }
            if (!NAME.matches(r.name) || r.code <= 0 || r.size !in 1..LIMIT || !HASH.matches(r.sha256)) throw UpdateException(Trouble.Server, "nonsense in version.json")
            return r
        }

        fun MessageDigest.hex() = digest().joinToString("") { "%02x".format(it) }
    }
}
