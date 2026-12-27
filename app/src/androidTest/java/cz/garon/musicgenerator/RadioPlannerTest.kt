package cz.garon.musicgenerator

import android.os.SystemClock
import android.util.Log
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Native
import cz.garon.musicgenerator.model.BandPart
import cz.garon.musicgenerator.model.Dial
import cz.garon.musicgenerator.model.Inspiration
import cz.garon.musicgenerator.model.RadioMode
import cz.garon.musicgenerator.model.RadioPlanner
import cz.garon.musicgenerator.model.Tuning
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import kotlin.math.abs
import kotlin.math.ceil
import kotlin.random.Random

/** Exercise the real composer profiles without starting the speaker or rendering audio. */
@RunWith(AndroidJUnit4::class)
class RadioPlannerTest {
    private val catalog = Catalog.load(InstrumentationRegistry.getInstrumentation().targetContext)
    private val styles = catalog.styles.map { it.id }

    private fun preview(t: Tuning) = Native.automatic(
        catalog.indices(t), FloatArray(t.mix.size) { t.mix[it].weight }, t.params(catalog::index),
    )

    // Same defaults as Playback.automatic. A manual dial must not become its own default.
    private fun automatic(t: Tuning) = preview(Tuning(t.mix, mood = t.mood, rhythm = t.rhythm, band = t.band))

    @Test
    fun allStylesKeepConnectedPreviewsAndRespectLocks() {
        val locked = Tuning.of("synthwave" to 60, "deephouse" to 40).copy(
            bpm = 137, mood = 2, rhythm = 1, morph = 4, key = 7, mode = 3, metre = 6, families = 19,
            dials = mapOf(Dial.Melody to 0.42f, Dial.Swing to 0.31f),
            band = mapOf(BandPart.Bass to "funk", BandPart.Lead to "piano"),
        )
        for (mode in RadioMode.entries) {
            val start = SystemClock.elapsedRealtime()
            val planner = RadioPlanner(styles, ::automatic, Random(1701))
            val unique = mutableListOf<Int>()
            val settings = mutableListOf<Int>()
            val deltas = mutableListOf<Double>()
            var changes = 0
            var returns = 0
            var worst = ""
            var largest = -1.0
            for (id in styles) {
                val home = Tuning.of(id to 1)
                val peers = Inspiration.circles.filter { id in it }.flatten().toSet()
                val visited = mutableSetOf(id)
                var previous = home
                var bpm = automatic(home)[0].toDouble()
                assertTrue(bpm.isFinite() && bpm > 0)
                var session = planner.start(home, mode, 16)
                val targets = mutableSetOf<Tuning>()
                repeat(48) {
                    val next = session.upcoming.first()
                    assertTrue(next.mix.size in 1..Tuning.MAX_STYLES)
                    assertEquals(next.mix.size, next.mix.map { it.style }.distinct().size)
                    assertTrue(next.mix.all { catalog.index(it.style) >= 0 && it.weight >= Tuning.MIN_SHARE - 0.0001f })
                    assertEquals(1.0, next.mix.sumOf { it.weight.toDouble() }, 0.0001)
                    assertEquals(100, next.percents().sum())
                    assertTrue(next.mix.any { previous.has(it.style) })
                    if (mode == RadioMode.Focus) {
                        assertEquals(home, next.copy(dials = home.dials))
                        assertTrue(next.dials.values.all { it in 0f..1f })
                    } else {
                        assertEquals(home, next.copy(mix = home.mix))
                        if (mode == RadioMode.Nearby) {
                            assertTrue(next.has(id))
                            if (peers.size > 1) assertTrue(next.mix.all { it.style in peers })
                        }
                    }
                    next.mix.forEach { visited.add(it.style) }
                    targets.add(next)
                    if (next != previous) changes++
                    if (next == home) returns++
                    // Auto BPM with the target's dials applied, including the energy curve in Focus.
                    val targetBpm = preview(next)[0].toDouble()
                    assertTrue(targetBpm.isFinite() && targetBpm > 0)
                    val delta = 100 * abs(targetBpm - bpm) / bpm
                    deltas.add(delta)
                    if (delta > largest) {
                        largest = delta
                        worst = "${previous.mix} -> ${next.mix}"
                    }
                    bpm = targetBpm
                    previous = next
                    val advanced = planner.advance(session)
                    assertEquals(session.upcoming.drop(1), advanced.upcoming.dropLast(1))
                    session = advanced
                }
                assertTrue("$mode from $id never varies", targets.size > 1)
                if (mode != RadioMode.Focus) assertTrue(visited.size > 1)
                unique.add(visited.size)
                settings.add(targets.size)
            }
            // A fixed tempo and pinned parts are checked separately from the Auto measurements.
            var pinned = planner.start(locked, mode, 16)
            repeat(8) {
                val next = pinned.upcoming.first()
                assertEquals(locked, next.copy(mix = locked.mix, dials = locked.dials))
                assertTrue(locked.dials.all { (dial, value) -> next.dials[dial] == value })
                if (mode == RadioMode.Focus) assertEquals(locked.mix, next.mix) else assertEquals(locked.dials, next.dials)
                pinned = planner.advance(pinned)
            }
            deltas.sort()
            val p95 = deltas[ceil(0.95 * deltas.size).toInt() - 1]
            val ms = SystemClock.elapsedRealtime() - start
            val summary = "unique styles min %d mean %.2f, distinct targets mean %.2f, Auto BPM change mean %.2f%% p95 %.2f%% max %.2f%%"
                .format(unique.min(), unique.average(), settings.average(), deltas.average(), p95, largest)
            Log.i("MusicTest", "radio $mode, ${styles.size} x 48 in $ms ms, $changes changes, $returns returns, $summary, $worst")
        }
    }
}
