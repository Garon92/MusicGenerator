package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.BandPart
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import cz.garon.musicgenerator.ui.LibraryHit
import cz.garon.musicgenerator.ui.LibrarySearch
import cz.garon.musicgenerator.ui.playedOn
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.time.Instant
import java.time.LocalDate
import java.time.ZoneId
import java.time.ZoneOffset

class LibrarySearchTest {
    private val opening = Tuning.of("dnb" to 70, "techno" to 30)
    private val change = TuningChange(8, Tuning.of("piano" to 1).copy(mood = 1).withPart(BandPart.Bass, "funk"))
    private val end = TuningChange(16, Tuning.of("dub" to 1).withPart(BandPart.Lead, "swing"))
    private val piece = Piece(8, 3, 0.4f, 0.8f, opening, changes = listOf(change, end))
    private val search = LibrarySearch(
        title = { if (it.seed == 8L) "Noční jízda" else "Jaro" },
        style = {
            when (it) {
                "dnb" -> "Drum & Bass"
                "piano" -> "Klavír"
                else -> it
            }
        },
        mood = { if (it == 1) "Vřelá" else "Klidná" },
        part = { if (it == BandPart.Bass) "Basa" else "Melodie" },
    )

    @Test
    fun titleAndOpeningDoNotSeekTheMap() {
        for (q in listOf("", "   ", "noční", "  NOcNi  jizda ", "jíZda", "techno", "drum & bass", "DNB", "JÍZDA techno")) {
            assertEquals(q, listOf(LibraryHit(piece)), search.find(listOf(piece), q))
        }
    }

    @Test
    fun findsTheFirstMatchingBarEvenWhenTheSettingDisappears() {
        for (q in listOf("klavir", "KLAVÍR", "VRELA", "Basa Funk", "nocni piano", "techno funk", "piano swing")) {
            assertEquals(q, listOf(LibraryHit(piece, change)), search.find(listOf(piece), q))
        }
        assertEquals(end, search.find(listOf(piece), "melodie swing").single().change)
        assertTrue(search.find(listOf(piece), "jizda rock").isEmpty())
    }

    @Test
    fun variantsOfOneSeedStaySeparateAndKeepTheirOrder() {
        val plain = piece.copy(changes = emptyList())
        val other = plain.copy(seed = 9)
        val all = listOf(plain, other, piece)
        assertEquals(listOf(plain, piece), search.find(all, "nocni").map { it.piece })
        assertEquals(listOf(piece), search.find(all, "funk").map { it.piece })
        assertEquals(all, search.find(all, "").map { it.piece })
    }

    @Test
    fun groupsHistoryByTheListenersLocalDay() {
        val late = piece.copy(at = Instant.parse("2026-03-28T23:15:00Z").toEpochMilli())
        assertEquals(LocalDate.of(2026, 3, 29), late.playedOn(ZoneId.of("Europe/Prague")))
        assertEquals(LocalDate.of(2026, 3, 28), late.playedOn(ZoneOffset.UTC))
        assertNull(piece.playedOn(ZoneOffset.UTC))
    }
}
