package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.MixPart
import cz.garon.musicgenerator.model.MixPart.Backing
import cz.garon.musicgenerator.model.MixPart.Bass
import cz.garon.musicgenerator.model.MixPart.Drums
import cz.garon.musicgenerator.model.MixPart.Lead
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class ListeningMixTest {
    private val normal = ListeningMix()

    @Test
    fun allPartsStartAtUnity() {
        assertNull(normal.solo)
        assertFalse(normal.silent)
        assertFalse(normal.changed)
        for (part in MixPart.entries) {
            assertEquals(100, normal.level(part))
            assertEquals(100, normal.effective(part))
            assertFalse(normal.muted(part))
            assertTrue(normal.toggleSolo(part).changed)
            assertTrue(normal.toggleMute(part).changed)
            assertTrue(normal.withLevel(part, 99).changed)
        }
    }

    @Test
    fun sliderClampsAndUnmutesOnlyItsPart() {
        val mix = normal.withLevel(Lead, Int.MAX_VALUE).toggleMute(Lead).toggleMute(Drums)
        assertEquals(150, mix.level(Lead))
        assertEquals(0, mix.effective(Lead))
        assertEquals(150, mix.toggleMute(Lead).effective(Lead))
        val raised = mix.withLevel(Lead, 113)
        assertFalse(raised.muted(Lead))
        assertEquals(113, raised.effective(Lead))
        assertTrue(raised.muted(Drums))
        assertEquals(0, raised.withLevel(Lead, Int.MIN_VALUE).level(Lead))
        assertEquals(normal, raised.withLevel(Lead, 100).toggleMute(Drums))
    }

    @Test
    fun switchingSoloLeavesLevelsAndMutesIntact() {
        val mix = normal.withLevel(Bass, 63).toggleMute(Bass).withLevel(Lead, 145)
        val bass = mix.toggleSolo(Bass)
        assertTrue(bass.muted(Bass))
        assertEquals(63, bass.effective(Bass))
        assertEquals(0, bass.effective(Lead))
        val lead = bass.toggleSolo(Lead)
        assertEquals(Lead, lead.solo)
        assertEquals(145, lead.effective(Lead))
        assertEquals(0, lead.effective(Bass))
        assertEquals(mix, lead.toggleSolo(Lead))
        val adjusted = lead.withLevel(Bass, 85)
        assertEquals(0, adjusted.effective(Bass))
        assertEquals(85, adjusted.toggleSolo(Lead).effective(Bass))
    }

    @Test
    fun mutingTheSoloAlwaysLeavesThatPartMuted() {
        val mix = normal.withLevel(Backing, 41)
        val muted = mix.toggleMute(Backing)
        for (start in listOf(mix, muted)) {
            assertEquals(muted, start.toggleSolo(Backing).toggleMute(Backing))
        }
    }

    @Test
    fun aZeroLevelCanBeAuditionedOrRestoredInOneTap() {
        val zero = normal.withLevel(Drums, 0)
        val solo = zero.toggleSolo(Drums)
        assertEquals(0, solo.level(Drums))
        assertEquals(100, solo.effective(Drums))
        assertEquals(zero, solo.toggleSolo(Drums))
        assertEquals(normal, zero.toggleMute(Drums))
        val muted = solo.toggleMute(Drums)
        assertTrue(muted.muted(Drums))
        assertEquals(0, muted.effective(Drums))
        assertEquals(normal, muted.toggleMute(Drums))
    }

    @Test
    fun pullingASoloDownToZeroDoesNotJumpBackToFullVolume() {
        val solo = normal.toggleMute(Lead).toggleSolo(Lead).withLevel(Lead, 1)
        assertEquals(Lead, solo.solo)
        assertEquals(1, solo.effective(Lead))
        val zero = solo.withLevel(Lead, 0)
        assertNull(zero.solo)
        assertEquals(0, zero.effective(Lead))
        assertEquals(100, zero.effective(Bass))
    }

    @Test
    fun restartKeepsTheMixUnderneathTheSolo() {
        val mix = normal.withLevel(Lead, 0).withLevel(Drums, 150)
            .withLevel(Bass, 1).withLevel(Backing, 72).toggleMute(Backing)
        assertEquals(mix, ListeningMix.decode(mix.encode()))
        for (part in MixPart.entries) {
            assertEquals(mix, ListeningMix.decode(mix.toggleSolo(part).encode()))
        }
    }

    @Test
    fun aSilentMixIsAllowedOnlyDuringThisSession() {
        val quiet = normal.toggleMute(Bass).toggleMute(Drums).withLevel(Lead, 0).withLevel(Backing, 0)
        assertTrue(quiet.silent)
        assertEquals(normal, ListeningMix.decode(quiet.encode()))
        val solo = quiet.toggleSolo(Lead)
        assertFalse(solo.silent)
        assertEquals(normal, ListeningMix.decode(solo.encode()))
        val barely = quiet.withLevel(Backing, 1)
        assertFalse(barely.silent)
        assertEquals(barely, ListeningMix.decode(barely.encode()))
    }

    @Test
    fun missingOrCorruptPreferencesFallBackSafely() {
        for (raw in listOf(null, "", "{", "[]", "not a mix")) {
            assertEquals(normal, ListeningMix.decode(raw))
        }
        val damaged = """{"lead":{"level":43,"muted":true},"drums":{"level":151},"bass":{"level":4294967297},
            "backing":{"level":1.5},"other":{"level":0},"solo":"bass"}"""
        assertEquals(normal.withLevel(Lead, 43).toggleMute(Lead), ListeningMix.decode(damaged))
    }
}
