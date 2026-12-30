package cz.garon.musicgenerator.model

import kotlin.math.roundToLong

data class SongBar(
    val section: Char,
    val inSection: Int,
    val startMs: Long,
    val energy: Float,
    val bpm: Double,
    val activity: Float,
    val parts: Int,
    /** The genres that play the piece by their places in the engine's list. Empty = nobody can say who plays what. */
    val cast: List<Int> = emptyList(),
    private val way: Char = '-',
) {
    /** Whose bar it is: all of them play together. In the pieces before 1.32 the band had a guest for a while. */
    val owners get() = if (cast.size < 2 || way in "bsftu") cast else listOf(cast[if (way == 'g') 1 else 0])
}

/** Time is measured along the actual tempo curve. All bar indices here start at zero. */
class SongMap private constructor(val bars: List<SongBar>, val durationMs: Long) {
    val sections = bars.indices.filter { bars[it].inSection == 0 }

    fun barAt(ms: Long): Int {
        val index = bars.binarySearchBy(ms) { it.startMs }
        return if (index >= 0) index else (-index - 2).coerceAtLeast(0)
    }

    fun time(bar: Int) = bars.getOrNull(bar)?.startMs ?: durationMs

    /** Bits in BarInfo.parts follow the four sound groups of Engine::setLevels. */
    fun audible(mix: ListeningMix): Boolean {
        val mask = MixPart.entries.fold(0) { bits, part ->
            if (mix.effective(part) == 0) bits else bits or (1 shl part.ordinal)
        }
        return bars.any { it.parts and mask != 0 }
    }

    companion object {
        private const val WIDTH = 11

        fun from(rows: DoubleArray): SongMap? {
            if (rows.isEmpty() || rows.size % WIDTH != 0) return null
            var elapsed = 0.0
            val bars = List(rows.size / WIDTH) { index ->
                val i = index * WIDTH
                val seconds = rows[i + 2]
                if (!seconds.isFinite() || seconds <= 0.0) return null
                val start = (elapsed * 1000).roundToLong()
                elapsed += seconds
                SongBar(
                    rows[i].toInt().toChar(), rows[i + 1].toInt(), start, rows[i + 3].toFloat(), rows[i + 4], rows[i + 5].toFloat(), rows[i + 6].toInt(),
                    List(3) { rows[i + 7 + it].toInt() }.filter { it >= 0 }.takeIf { it.size > 1 }.orEmpty(), rows[i + 10].toInt().toChar(),
                )
            }
            return SongMap(bars, (elapsed * 1000).roundToLong())
        }
    }
}
