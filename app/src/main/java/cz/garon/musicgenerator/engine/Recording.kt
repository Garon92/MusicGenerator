package cz.garon.musicgenerator.engine

import cz.garon.musicgenerator.model.ChordChart
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Share
import cz.garon.musicgenerator.model.SongMap
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange

/** Playback and export use the same score. Each JNI row is a bar number, the
 * number of styles, their (index, weight) pairs. Omitted settings use native defaults. */
class Recording(private val catalog: Catalog) {
    private fun rows(piece: Piece) = Array(piece.changes.size + 1) { i ->
        if (i == 0) row(0, piece.tuning)
        else piece.changes[i - 1].let { row(it.bar, it.tuning) }
    }

    fun map(piece: Piece) = SongMap.from(Native.songMap(piece.seed, piece.key, piece.startMode, piece.startBpm, rows(piece), piece.generation))

    fun chords(piece: Piece) = ChordChart.from(Native.chordChart(piece.seed, piece.key, piece.startMode, piece.startBpm, rows(piece), piece.generation))

    fun play(handle: Long, piece: Piece, revision: Int = 0, fromBar: Int = 0, ticket: Long = 0) {
        Native.replay(handle, piece.seed, piece.key, piece.startMode, piece.startBpm, rows(piece), revision, piece.generation, fromBar, ticket)
    }

    fun read(handle: Long, frame: Long, now: Now, timestamp: Long): Piece? {
        val rows = Native.timelineAt(handle, frame) ?: return null
        if (rows.isEmpty()) return null
        return Piece(
            Native.seedAt(handle, frame), now.startKey, now.valence, now.liveliness, tuning(rows.first()), timestamp,
            now.startMode, Native.startBpmAt(handle, frame),
            rows.drop(1).map { TuningChange(it[0].toInt(), tuning(it)) },
            generation = now.generation,
        )
    }

    private fun row(bar: Int, tuning: Tuning): FloatArray {
        val out = FloatArray(2 + 2 * tuning.mix.size)
        out[0] = bar.toFloat()
        out[1] = tuning.mix.size.toFloat()
        tuning.mix.forEachIndexed { i, share ->
            out[2 + 2 * i] = catalog.index(share.style).toFloat()
            out[3 + 2 * i] = share.weight
        }
        return out
    }

    private fun tuning(row: FloatArray): Tuning {
        val mix = List(row[1].toInt()) { i -> Share(catalog.styles[row[2 + 2 * i].toInt()].id, row[3 + 2 * i]) }
        return Tuning(mix)
    }
}
