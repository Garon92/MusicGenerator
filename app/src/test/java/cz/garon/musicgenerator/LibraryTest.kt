package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.Library
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers

class LibraryTest {
    @get:Rule val folder = TemporaryFolder()
    private val scope = CoroutineScope(Dispatchers.Default)

    private fun open() = Library(folder.root.resolve("library.json"), scope)
    private fun piece(seed: Long) = Piece(seed, 4, 0.3f, 0.8f, Tuning.of("dub" to 1), 5)

    @Test
    fun comesBackAfterRestart() {
        val a = open()
        a.set(Tuning.of("folk" to 60, "dub" to 40).copy(bpm = 90))
        a.savePreset("Můj „mix“", a.tuning.value, 1)
        assertTrue(a.toggleFavourite(piece(-9_000_000_000_000_000_001L)))
        a.played(piece(3))
        a.write()
        val b = open()
        assertEquals(90, b.tuning.value.bpm)
        assertEquals("Můj „mix“", b.presets.value.single().name)
        assertEquals(-9_000_000_000_000_000_001L, b.favourites.value.single().seed)
        assertEquals(3L, b.history.value.single().seed)
        assertTrue(b.isFavourite(-9_000_000_000_000_000_001L))
        assertFalse(b.toggleFavourite(piece(-9_000_000_000_000_000_001L)))
    }

    @Test
    fun brokenFileIsNoDisaster() {
        folder.root.resolve("library.json").writeText("{\"tuning\": {\"mix\": 5}, \"presets\": [1, null")
        assertEquals(Library.FIRST, open().tuning.value)
    }

    @Test
    fun historyHasALimitAndNoTwins() {
        val a = open()
        for (i in 1..100L) a.played(piece(i))
        a.played(piece(70))
        assertEquals(Library.HISTORY, a.history.value.size)
        assertEquals(70L, a.history.value.first().seed)
        assertEquals(1, a.history.value.count { it.seed == 70L })
    }

    @Test
    fun sameNameReplacesThePreset() {
        val a = open()
        a.savePreset("x", Tuning.of("dub" to 1), 1)
        a.savePreset("x", Tuning.of("folk" to 1), 2)
        assertEquals("folk", a.presets.value.single().tuning.mix.single().style)
    }
}
