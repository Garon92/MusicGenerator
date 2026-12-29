package cz.garon.musicgenerator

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
    private val change = TuningChange(8, Tuning.of("piano" to 1, "funk" to 1))
    private val end = TuningChange(16, Tuning.of("dub" to 1, "swing" to 1))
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
    )

    @Test
    fun titleAndOpeningDoNotSeekTheMap() {
        for (q in listOf("", "   ", "noční", "  NOcNi  jizda ", "jíZda", "techno", "drum & bass", "DNB", "JÍZDA techno")) {
            assertEquals(q, listOf(LibraryHit(piece)), search.find(listOf(piece), q))
        }
    }

    @Test
    fun findsTheFirstMatchingBarEvenWhenTheSettingDisappears() {
        for (q in listOf("klavir", "KLAVÍR", "Funk", "nocni piano", "techno funk", "piano swing")) {
            assertEquals(q, listOf(LibraryHit(piece, change)), search.find(listOf(piece), q))
        }
        assertEquals(end, search.find(listOf(piece), "dub swing").single().change)
        assertTrue(search.find(listOf(piece), "jizda rock").isEmpty())
    }

    /** Only two genres of a larger mix play in one piece. Whoever looks for another one does not want this piece. */
    @Test
    fun findsOnlyTheGenresThatPlay() {
        val mix = Tuning.of("dnb" to 50, "techno" to 30, "piano" to 20)
        val duo = piece.copy(tuning = mix, changes = listOf(TuningChange(8, Tuning.of("dnb" to 30, "techno" to 30, "piano" to 40))))
        val old = duo.copy(seed = 9, generation = 12)
        val search = LibrarySearch(title = { "Jaro" }, style = { it }, cast = { if (it.generation == 12) null else listOf("techno", "dnb") })
        assertEquals(listOf(LibraryHit(duo), LibraryHit(old)), search.find(listOf(duo, old), "dnb techno"))
        assertEquals(listOf(LibraryHit(old)), search.find(listOf(duo, old), "piano"))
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
