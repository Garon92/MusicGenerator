package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.BandPart
import cz.garon.musicgenerator.model.Dial
import cz.garon.musicgenerator.model.Inspiration
import cz.garon.musicgenerator.model.Library
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.RadioMode
import cz.garon.musicgenerator.model.RadioPlanner
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import cz.garon.musicgenerator.model.canFocus
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.cancel
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import kotlin.random.Random

class RadioTest {
    @get:Rule val folder = TemporaryFolder()
    private val styles = Inspiration.circles.flatten().distinct()
    private val home = Library.FIRST.copy(
        bpm = 133, rhythm = 1, mood = 3, morph = 4, key = 6, mode = 2, metre = 7, families = 3,
        band = mapOf(BandPart.Bass to "funk", BandPart.Drums to "garage"),
        dials = mapOf(Dial.Melody to 0.7f, Dial.Swing to 0.1f),
    )
    private val automatic = FloatArray(14) { if (it == 0) 113f else 0.6f }
    private fun planner(seed: Int) = RadioPlanner(styles, { automatic }, Random(seed))

    @Test
    fun nearHomeRetainsTheMainStyleAndReturnsToTheExactRecipe() {
        val p = planner(123)
        var s = p.start(home, RadioMode.Nearby, 16)
        val guests = mutableSetOf<String>()
        repeat(30) {
            val a = s.upcoming.first()
            val b = s.upcoming[1]
            val guest = a.mix.last().style
            guests.add(guest)
            assertFalse(home.has(guest))
            assertTrue(Inspiration.circles.any { "synthwave" in it && guest in it })
            assertTrue(a.share(guest) < b.share(guest))
            assertTrue(b.share(guest) > s.upcoming[2].share(guest))
            assertEquals("synthwave", b.mix.maxBy { it.weight }.style)
            s = p.advance(s)
            assertEquals(home, s.upcoming[2])
            repeat(3) { s = p.advance(s) }
        }
        assertTrue(guests.size >= 4)
    }

    @Test
    fun hundredsOfChangesPreserveAllLocksAndPreviewOrder() {
        for (mode in listOf(RadioMode.Nearby, RadioMode.Explore)) {
            val p = planner(77)
            for (size in 1..5) {
                val start = home.copy(mix = Tuning.of(*styles.take(size).map { it to 1 }.toTypedArray()).mix)
                var s = p.start(start, mode, 32)
                var current = start
                repeat(120) { i ->
                    val next = s.upcoming.first()
                    assertEquals(i, s.steps)
                    assertEquals(3, s.upcoming.size)
                    assertEquals(start, next.copy(mix = start.mix))
                    assertTrue(next.mix.any { current.has(it.style) })
                    assertNotEquals(current, next)
                    assertEquals(next.mix.size, next.mix.distinctBy { it.style }.size)
                    assertTrue(next.mix.size in 1..5 && next.mix.all { it.weight >= Tuning.MIN_SHARE - 0.00001f })
                    assertEquals(100, next.percents().sum())
                    assertEquals(next, Tuning.from(JSONObject(next.toJson().toString()), styles::contains))
                    val later = p.advance(s)
                    assertEquals(s.upcoming.drop(1), later.upcoming.take(2))
                    s = later
                    current = next
                }
            }
        }
    }

    @Test
    fun focusLeavesManualControlsAloneAndDoesNotDriftTowardSilence() {
        val p = planner(2)
        var s = p.start(home, RadioMode.Focus, 64)
        val energy = mutableSetOf<Float>()
        repeat(250) {
            val t = s.upcoming.first()
            assertEquals(home, t.copy(dials = home.dials))
            for ((dial, manual) in home.dials) assertEquals(manual, t.dials[dial])
            assertTrue(t.dials.getValue(Dial.Energy) in 0.35f..0.59f)
            assertTrue(t.dials.getValue(Dial.Density) in 0.35f..0.59f)
            assertTrue(t.dials.getValue(Dial.Surprise) < 0.31f)
            energy.add(t.dials.getValue(Dial.Energy))
            s = p.advance(s)
        }
        assertTrue(energy.size in 5..10)
        assertFalse(home.copy(dials = Dial.entries.associateWith { 0.5f }).canFocus)
    }

    @Test
    fun switchingModesKeepsTheCurrentStylesAndOriginalWayHome() {
        val p = planner(18)
        val explored = p.start(home, RadioMode.Explore, 16).upcoming[1]
        assertNotEquals(home.mix, explored.mix)
        val session = p.start(home, RadioMode.Focus, 8, explored)
        val focused = session.upcoming.first()
        assertEquals(explored.mix, focused.mix)
        assertEquals(home, session.home)
        val roaming = p.start(home, RadioMode.Explore, 32, focused)
        assertEquals(home.dials, roaming.upcoming.first().dials)
        assertEquals(home, roaming.home)
    }

    @Test
    fun aRestartRecallsTheOriginalMixButTheFavouritePlaysTheHeardChanges() {
        val scope = CoroutineScope(Dispatchers.Default)
        val file = folder.root.resolve("radio.json")
        fun reopen() = Library(file, scope)
        try {
            val library = reopen()
            library.set(home)
            val live = planner(33).start(home, RadioMode.Explore, 32).upcoming.first()
            library.set(live, persist = false)
            assertEquals(live, library.tuning.value)
            val piece = Piece(8, 6, 0.27f, 0.69f, home, changes = listOf(TuningChange(32, live)))
            library.played(piece)
            library.toggleFavourite(piece)
            library.write()
            val copy = reopen()
            assertEquals(home, copy.tuning.value)
            assertEquals(piece, copy.favourites.value.single())
            assertEquals(piece, copy.history.value.single())
            library.set(live)
            library.write()
            assertEquals(live, reopen().tuning.value)
        } finally {
            scope.cancel()
        }
    }
}
