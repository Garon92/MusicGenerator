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
    /** Places of the genres in the engine's list, -1 = nobody leads. */
    val leader: Int = -1,
    val guest: Int = -1,
    private val way: Char = '-',
) {
    /** The guest's own band plays. */
    val visited get() = way == 'g'

    /** The guest plays with the band for more than an answer or an accompaniment. */
    val shared get() = way in "sftu"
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
        private const val WIDTH = 10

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
                    rows[i + 7].toInt(), rows[i + 8].toInt(), rows[i + 9].toInt().toChar(),
                )
            }
            return SongMap(bars, (elapsed * 1000).roundToLong())
        }
    }
}
