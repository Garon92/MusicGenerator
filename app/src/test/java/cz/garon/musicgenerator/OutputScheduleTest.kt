package cz.garon.musicgenerator

import cz.garon.musicgenerator.engine.OutputSchedule
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class OutputScheduleTest {
    @Test
    fun steadyPlaybackSleepsUntilARefillIsDue() {
        for (rate in listOf(44100, 48000)) {
            val schedule = OutputSchedule(rate)
            for (visible in listOf(true, false)) {
                val size = schedule.target(visible, 0)
                val batch = schedule.batch(visible, size)
                var elapsed = 0L
                var wakes = 0
                var queued = size
                // Model a playback head reported in 20 ms bursts and rendering at 20% of real time.
                fun advance(ms: Long) {
                    val bursts = (elapsed + ms) / 20 - elapsed / 20
                    elapsed += ms
                    queued -= bursts.toInt() * (rate / 50)
                    assertTrue("insufficient reserve at $elapsed ms", queued > size / 3)
                }
                while (elapsed < 60_000) {
                    val room = size - queued
                    if (room >= batch) {
                        advance(room * 200L / rate)
                        queued += room
                    } else {
                        advance(schedule.waitMs(batch - room, visible, stalled = false, fading = false, timing = false))
                        wakes++
                    }
                }
                assertTrue("$wakes wakeups per minute at $rate Hz, visible=$visible", wakes <= if (visible) 1200 else 150)
            }
        }
    }

    @Test
    fun fallbackOutputLeavesSpaceForSlowRenderingAndUnderrunsIncreaseTheReserve() {
        val schedule = OutputSchedule(48000)
        val small = 15000
        assertTrue(schedule.batch(false, small) in 1..small / 2)
        assertTrue(schedule.target(true, 1) > schedule.target(true, 0))
        assertEquals(schedule.target(true, 4), schedule.target(true, 50))
        assertTrue(schedule.target(false, 0) > schedule.target(true, 4))
    }

    @Test
    fun fadeStartAndTimerCannotWaitForALongBackgroundBuffer() {
        val schedule = OutputSchedule(48000)
        val batch = schedule.batch(false, schedule.target(false, 0))
        fun delay(stalled: Boolean = false, fading: Boolean = false, timing: Boolean = false) =
            schedule.waitMs(batch, false, stalled, fading, timing)
        assertTrue(delay() > 500)
        assertTrue(delay(stalled = true) <= 30)
        assertTrue(delay(fading = true) <= 15)
        assertTrue(delay(timing = true) <= 250)
        assertTrue(schedule.waitMs(1, true, false, false, false) > 0)
    }
}
