package cz.garon.musicgenerator.ui

import cz.garon.musicgenerator.model.BandPart
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import java.text.Normalizer
import java.time.Instant
import java.time.LocalDate
import java.time.ZoneId
import java.util.Locale

/** Missing times on old entries must not appear as January 1970. */
internal fun Piece.playedOn(zone: ZoneId): LocalDate? =
    if (at > 0) Instant.ofEpochMilli(at).atZone(zone).toLocalDate() else null

/** A title or opening match opens the whole map. A later match points to that change. */
internal data class LibraryHit(val piece: Piece, val change: TuningChange? = null)

private val marks = Regex("\\p{M}+")
private val separators = Regex("[^\\p{L}\\p{N}]+")
private fun String.searchable(): String =
    Normalizer.normalize(lowercase(Locale.ROOT), Normalizer.Form.NFD)
        .replace(marks, "").replace(separators, " ").trim()

/** Keep the displayed names and the original style ids searchable, including pinned parts outside the mix. */
internal class LibrarySearch(
    private val title: (Piece) -> String,
    private val style: (String) -> String,
    private val mood: (Int) -> String,
    private val part: (BandPart) -> String,
) {
    private fun describe(t: Tuning) = buildString {
        for (share in t.mix) append(" ${style(share.style)} ${share.style}")
        if (t.mood >= 0) append(" ${mood(t.mood)}")
        for ((role, id) in t.band) append(" ${part(role)} ${role.id} ${style(id)} $id")
    }.searchable()

    fun find(pieces: List<Piece>, query: String): List<LibraryHit> {
        val text = query.searchable()
        if (text.isEmpty()) return pieces.map { LibraryHit(it) }
        val terms = text.split(' ').distinct()
        return pieces.mapNotNull { p ->
            val name = title(p).searchable()
            val opening = describe(p.tuning)
            val missing = terms.filterNot { it in name || it in opening }.toMutableList()
            if (missing.isEmpty()) return@mapNotNull LibraryHit(p)

            // Words can span the initial mix and several changes. Jump to the first relevant change.
            var first: TuningChange? = null
            for (change in p.changes) {
                val words = describe(change.tuning)
                if (missing.removeAll { it in words } && first == null) first = change
                if (missing.isEmpty()) return@mapNotNull LibraryHit(p, first)
            }
            null
        }
    }
}
