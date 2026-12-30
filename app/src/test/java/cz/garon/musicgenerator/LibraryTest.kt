package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.CURRENT_GENERATION
import cz.garon.musicgenerator.model.Library
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import org.json.JSONObject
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
        a.set(Tuning.of("folk" to 60, "dub" to 40))
        a.savePreset("Můj „mix“", a.tuning.value, 1)
        assertTrue(a.toggleFavourite(piece(-9_000_000_000_000_000_001L)))
        a.played(piece(3))
        a.write()
        val b = open()
        assertEquals(a.tuning.value, b.tuning.value)
        assertEquals("Můj „mix“", b.presets.value.single().name)
        assertEquals(-9_000_000_000_000_000_001L, b.favourites.value.single().seed)
        assertEquals(3L, b.history.value.single().seed)
        assertTrue(b.isFavourite(-9_000_000_000_000_000_001L))
        assertFalse(b.toggleFavourite(piece(-9_000_000_000_000_000_001L)))
    }

    @Test
    fun silenceComesBackAfterRestart() {
        open().run {
            set(Tuning.EMPTY)
            write()
        }
        assertEquals(Tuning.EMPTY, open().tuning.value)
    }

    @Test
    fun keepsIntroTempoAndEveryAppliedChange() {
        val initial = Tuning.of("dub" to 3, "folk" to 1).divided(0, 0.71123457f)
        val slower = initial.divided(0, 0.27f)
        val last = slower.divided(0, 0.87654322f)
        val p = piece(42).copy(
            tuning = initial, startMode = 2, startBpm = 101.23456789012345,
            changes = listOf(TuningChange(1, slower), TuningChange(29, last)),
        )
        val a = open()
        a.played(p)
        a.toggleFavourite(p)
        a.write()
        val b = open()
        assertEquals(p, b.history.value.single())
        assertEquals(p, b.favourites.value.single())
        assertEquals(last, b.history.value.single().finalTuning)
    }

    @Test
    fun variantsOfOnePieceCanBeKeptAndRemovedSeparately() {
        val original = piece(42)
        val variation = original.copy(changes = listOf(TuningChange(8, original.tuning.toggle("funk"))))
        assertFalse(original.sameVersion(variation))
        assertFalse(original.sameVersion(original.copy(key = 2)))
        assertFalse(original.sameVersion(original.copy(tuning = variation.finalTuning)))
        val a = open()
        assertTrue(a.toggleFavourite(original))
        assertFalse(a.isFavourite(variation))
        assertTrue(a.toggleFavourite(variation))
        a.played(original)
        a.played(variation)
        a.write()
        val b = open()
        assertEquals(listOf(variation, original), b.favourites.value)
        assertEquals(listOf(variation), b.history.value)
        val replay = original.copy(at = 99, valence = 0.6f, energy = 0.9f, startMode = 1, startBpm = 100.5)
        assertTrue(b.isFavourite(replay))
        assertFalse(b.toggleFavourite(replay))
        assertEquals(listOf(variation), b.favourites.value)
    }

    @Test
    fun ignoresOldManualSettingsInEveryStoredMix() {
        val intro = Tuning.of("dnb" to 1)
        val change = Tuning.of("techno" to 3, "dnb" to 2)
        val old = intro.toJson().put("band", JSONObject().put("lead", "folk")).put("bpm", 75)
        val newer = change.toJson().put("families", 7).put("mood", 3)
        val song = """{"seed":"12","tuning":$old,"changes":[{"bar":8,"tuning":$newer}]}"""
        val file = folder.root.resolve("library.json")
        file.writeText("""{"version":3,"tuning":$old,"presets":[{"name":"My mix","tuning":$newer}],
            "favourites":[$song],"history":[$song]}""")
        val library = open()
        assertEquals(intro, library.tuning.value)
        assertEquals(change, library.presets.value.single().tuning)
        assertEquals(intro, library.favourites.value.single().tuning)
        assertEquals(change, library.history.value.single().finalTuning)
        library.write()
        assertEquals(library.favourites.value, open().favourites.value)
        for (field in listOf("families", "band", "mood", "bpm")) assertFalse(file.readText().contains(field))
    }

    @Test
    fun readsAndResavesVersionOne() {
        val old = """{"mix":[{"s":"folk","w":700},{"s":"dub","w":300}],"dials":{"Energy":350}}"""
        val song = """{"seed":"-8","key":4,"valence":0.3,"energy":0.8,"tuning":$old,"at":5}"""
        folder.root.resolve("library.json").writeText(
            """{"version":1,"tuning":$old,"presets":[{"name":"old","tuning":$old}],"favourites":[$song],"history":[$song]}""",
        )
        val t = Tuning.of("folk" to 70, "dub" to 30)
        val expected = piece(-8).copy(tuning = t, generation = 1)
        val a = open()
        assertEquals(t, a.favourites.value.single().finalTuning)
        a.write()
        val b = open()
        assertEquals(t, b.tuning.value)
        assertEquals(t, b.presets.value.single().tuning)
        assertEquals(expected, b.favourites.value.single())
        assertEquals(expected, b.history.value.single())
    }

    @Test
    fun olderRecordingsKeepTheirComposerAlongsideNewOnes() {
        val target = Tuning.of("folk" to 1).toggle("swing")
        val fresh = piece(42).copy(startMode = 2, startBpm = 145.25, changes = listOf(TuningChange(8, target)))
        assertEquals(CURRENT_GENERATION, fresh.generation)
        val old = fresh.copy(generation = 1)
        val song = """{"seed":"42","key":4,"valence":0.3,"energy":0.8,"at":5,"tuning":${old.tuning.toJson()},
            "startMode":2,"startBpm":145.25,"changes":[{"bar":8,"tuning":${target.toJson()}}]}"""
        folder.root.resolve("library.json").writeText("""{"version":2,"favourites":[$song],"history":[$song]}""")
        val a = open()
        assertEquals(old, a.history.value.single())
        assertTrue(a.isFavourite(old))
        assertFalse(a.isFavourite(fresh))
        assertFalse(old.sameVersion(fresh))
        assertTrue(a.toggleFavourite(fresh))
        val another = fresh.copy(seed = 99)
        a.played(another)
        a.write()

        val b = open()
        assertEquals(listOf(another, old), b.history.value)
        assertEquals(listOf(fresh, old), b.favourites.value)
        assertFalse(b.toggleFavourite(old.copy(at = 50)))
        assertEquals(fresh, b.favourites.value.single())
        assertEquals(CURRENT_GENERATION, b.favourites.value.single().generation)
    }

    @Test
    fun allComposerGenerationsCoexistInTheSameLibraryFormat() {
        val drums = Tuning.of("dub" to 1).toggle("house")
        val current = piece(42).copy(changes = listOf(TuningChange(8, drums)))
        assertEquals(19, current.generation)
        val older = (1 until CURRENT_GENERATION).map { current.copy(generation = it) }
        val history = older.mapIndexed { index, p -> p.copy(seed = current.seed + index) }

        // A library from 1.16 can already contain ten versions of the same favourite.
        // History keeps just the last version per seed.
        fun songs(pieces: List<Piece>) = pieces.joinToString { p ->
            """{"seed":"${p.seed}","key":4,"valence":0.3,"energy":0.8,"at":5,"tuning":${p.tuning.toJson()},
                "generation":${p.generation},"changes":[{"bar":8,"tuning":${drums.toJson()}}]}"""
        }
        val file = folder.root.resolve("library.json")
        file.writeText("""{"version":3,"favourites":[${songs(older)}],"history":[${songs(history)}]}""")
        val a = open()
        assertEquals(history, a.history.value)
        assertEquals(older, a.favourites.value)
        assertFalse(a.isFavourite(current))
        assertTrue(a.toggleFavourite(current))
        val another = current.copy(seed = 99)
        a.played(another)
        a.write()

        assertEquals(3, JSONObject(file.readText()).getInt("version"))
        val b = open()
        assertEquals(listOf(another) + history, b.history.value)
        assertEquals(listOf(current) + older, b.favourites.value)
        assertFalse(b.toggleFavourite(older.last().copy(at = 99)))
        assertEquals(listOf(current) + older.dropLast(1), b.favourites.value)
        b.played(current)
        assertEquals(listOf(current, another) + history.drop(1), b.history.value)
    }

    @Test
    fun damagedChangesDoNotLoseThePiece() {
        val t = piece(42).tuning
        val json = t.toJson()
        val faster = t.toggle("dnb")
        val changes = listOf(-1, 0, 1.5, 4294967297L, 4097, 4096, 1).joinToString { """{"bar":$it,"tuning":$json}""" }
        folder.root.resolve("library.json").writeText(
            """{"favourites":[{"seed":"42","tuning":$json,"startMode":9,"startBpm":"Infinity","generation":-1,
                "energy":"NaN","valence":"-Infinity","changes":[$changes, null,
                {"bar":1,"tuning":${faster.toJson()}},{"bar":2,"tuning":{}},{"bar":1}]}]}""",
        )
        val p = open().favourites.value.single()
        assertEquals(1, p.generation)
        assertEquals(0, p.startMode)
        assertEquals(0.0, p.startBpm, 0.0)
        assertEquals(0.5f, p.valence)
        assertEquals(0.5f, p.energy)
        assertEquals(listOf(TuningChange(1, faster), TuningChange(4096, t)), p.changes)
    }

    @Test
    fun brokenFileIsNoDisaster() {
        folder.root.resolve("library.json").writeText("{\"tuning\": {\"mix\": 5}, \"presets\": [1, null")
        assertEquals(Tuning.EMPTY, open().tuning.value)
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
    fun suggestedNamesLeaveEarlierArrangementsAlone() {
        val a = open()
        val t = piece(1).tuning
        assertEquals("Dub", a.suggestPresetName(" Dub "))
        a.savePreset("Dub", t, 1)
        val second = a.suggestPresetName("Dub")
        assertEquals("Dub (2)", second)
        a.savePreset(second, t.toggle("funk"), 2)
        assertEquals("Dub (3)", a.suggestPresetName("Dub"))
        assertEquals(t, a.presets.value.last().tuning)
        a.delete(a.presets.value.first())
        assertEquals(second, a.suggestPresetName("Dub"))
    }

    @Test
    fun suggestedNamesAlwaysLeaveRoomForTheNumber() {
        val a = open()
        val base = "ž".repeat(75)
        for (i in 1..11) {
            val suffix = if (i == 1) "" else " ($i)"
            val name = a.suggestPresetName(base)
            assertEquals(base.take(60 - suffix.length) + suffix, name)
            a.savePreset(name, Tuning.of("dub" to 1), i.toLong())
        }
        assertEquals(11, a.presets.value.size)
        val prefix = "A".repeat(59)
        assertEquals(prefix, a.suggestPresetName(prefix + "🎷"))
    }

    @Test
    fun aDeletedPresetReturnsToItsPlace() {
        val a = open()
        for (i in 1..3L) a.savePreset("mix $i", Tuning.of("dub" to 1), i)
        val middle = a.presets.value[1]
        a.delete(middle)
        assertEquals(listOf("mix 3", "mix 1"), a.presets.value.map { it.name })
        a.restore(middle)
        assertEquals(listOf("mix 3", "mix 2", "mix 1"), a.presets.value.map { it.name })
    }

    @Test
    fun theHintLeavesForGood() {
        assertFalse(open().skilled.value)
        open().run { learned(); write() }
        assertTrue(open().skilled.value)
    }

    @Test
    fun theVoiceStaysOffUntilItIsWantedAgain() {
        assertTrue(open().voices.value)
        open().run { sing(false); write() }
        assertFalse(open().voices.value)
        open().run { sing(true); write() }
        assertTrue(open().voices.value)
    }

    @Test
    fun sameNameReplacesThePreset() {
        val a = open()
        a.savePreset("x", Tuning.of("dub" to 1), 1)
        a.savePreset("x", Tuning.of("folk" to 1), 2)
        assertEquals("folk", a.presets.value.single().tuning.mix.single().style)
    }
}
