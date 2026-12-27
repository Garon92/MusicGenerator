package cz.garon.musicgenerator

import cz.garon.musicgenerator.update.Package
import cz.garon.musicgenerator.update.Release
import cz.garon.musicgenerator.update.Release.Companion.hex
import cz.garon.musicgenerator.update.Trouble
import cz.garon.musicgenerator.update.UpdateException
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.ByteArrayOutputStream
import java.security.MessageDigest

class ReleaseTest {
    private val file = ByteArray(300_000) { (it * 31 % 251).toByte() }
    private val sha = MessageDigest.getInstance("SHA-256").apply { update(file) }.hex()
    private val release = Release("1.2.0", 40, file.size.toLong(), sha, emptyList())
    private val installed = Package("cz.garon.musicgenerator", 39, "aa")

    private fun trouble(f: () -> Unit) = assertThrows(UpdateException::class.java) { f() }.trouble
    private fun json(name: String = "1.2.0", code: String = "40", size: String = "300000", hash: String = sha, more: String = "") = """{"name":"$name","code":$code,"size":$size,"sha256":"$hash"$more}"""

    @Test
    fun readsWhatTheReleaseWorkflowWrites() {
        val r = Release.parse(json(more = ""","changes":["První", " ", "Druhá"]"""))
        assertEquals(release.copy(changes = listOf("První", "Druhá")), r)
        assertEquals("https://github.com/Garon92/MusicGenerator/releases/download/v1.2.0-40/MusicGenerator.apk", r.url)
    }

    @Test
    fun refusesNonsense() {
        for (t in listOf("", "[]", "<html>", json(name = "../../evil"), json(name = "1.0/x"), json(code = "0"), json(code = "\"x\""), json(size = "-1"), json(size = "999999999999"), json(hash = "abc"))) {
            assertEquals(t, Trouble.Server, trouble { Release.parse(t) })
        }
    }

    @Test
    fun copiesAWholeFile() {
        val out = ByteArrayOutputStream()
        var last = 0f
        release.copy(file.inputStream(), out) { assertTrue(it >= last); last = it }
        assertArrayEquals(file, out.toByteArray())
        assertEquals(1f, last)
    }

    @Test
    fun refusesDamagedFiles() {
        val sink = ByteArrayOutputStream()
        assertEquals(Trouble.Damaged, trouble { release.copy(file.copyOf(200_000).inputStream(), sink) {} })
        assertEquals(Trouble.Damaged, trouble { release.copy((file + 1).inputStream(), sink) {} })
        assertEquals(Trouble.Damaged, trouble { release.copy(file.clone().also { it[7] = 99 }.inputStream(), sink) {} })
    }

    @Test
    fun acceptsOnlyThisAppByThisAuthor() {
        release.check(installed, Package("cz.garon.musicgenerator", 40, "aa"))
        assertEquals(Trouble.WrongApp, trouble { release.check(installed, Package("cz.garon.other", 40, "aa")) })
        assertEquals(Trouble.WrongSignature, trouble { release.check(installed, Package("cz.garon.musicgenerator", 40, "bb")) })
        assertEquals(Trouble.Damaged, trouble { release.check(installed, Package("cz.garon.musicgenerator", 41, "aa")) })
        assertEquals("never back to an older version", Trouble.Damaged, trouble { release.check(installed.copy(code = 40), Package("cz.garon.musicgenerator", 40, "aa")) })
    }
}
