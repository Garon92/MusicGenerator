package cz.garon.musicgenerator.model

/** The phase is the fraction of a bar where this chord starts, not a beat count. */
data class ChordCue(
    val bar: Int,
    val metre: Int,
    val phase: Float,
    val root: Int,
    val bass: Int,
    val mask: Int,
    val sharps: Boolean,
    val name: String,
) {
    fun label(english: Boolean): String = label(name, english)

    /** The mask includes the bass, even when it is outside the chord. */
    fun tones(english: Boolean): List<String> = buildList {
        val notes = if (sharps) sharpNames else flatNames
        for (step in 0 until 12) {
            val pc = (root + step) % 12
            if (mask and (1 shl pc) != 0) add(label(notes[pc], english))
        }
    }

    companion object {
        private val flatNames = listOf("C", "D♭", "D", "E♭", "E", "F", "G♭", "G", "A♭", "A", "B♭", "B")
        private val sharpNames = listOf("C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B")
        private val englishB = Regex("(^|/)B(♭?)")

        /** Localise only the root and slash bass. Keep extensions such as 6/9 and m7♭5 intact. */
        fun label(name: String, english: Boolean): String {
            if (english || 'B' !in name) return name
            return englishB.replace(name) {
                it.groupValues[1] + if (it.groupValues[2].isEmpty()) "H" else "B"
            }
        }
    }
}

class ChordChart private constructor(val bars: List<List<ChordCue>>) {
    fun at(bar: Int, phase: Float): ChordCue {
        if (bar < 0) return bars.first().first()
        if (bar >= bars.size) return bars.last().last()
        val cues = bars[bar]
        return cues.lastOrNull { it.phase <= phase } ?: cues.first()
    }

    /** A different spelling of the same harmony does not require the player to move. */
    fun next(cue: ChordCue): ChordCue? {
        for (i in cue.bar.coerceAtLeast(0) until bars.size) {
            for (candidate in bars[i]) {
                if (i == cue.bar && candidate.phase <= cue.phase) continue
                if (candidate.root != cue.root || candidate.bass != cue.bass || candidate.mask != cue.mask) return candidate
            }
        }
        return null
    }

    companion object {
        fun from(rows: Array<String>): ChordChart? {
            if (rows.isEmpty()) return null
            val bars = mutableListOf<MutableList<ChordCue>>()
            for (row in rows) {
                val fields = row.split('\t', limit = 9)
                if (fields.size != 8) return null
                val bar = fields[0].toIntOrNull()?.takeIf { it >= 0 } ?: return null
                val metre = fields[1].toIntOrNull()?.takeIf { it == 3 || it == 4 || it == 6 || it == 7 } ?: return null
                val phase = fields[2].toFloatOrNull()?.takeIf { it >= 0f && it < 1f } ?: return null
                val root = fields[3].toIntOrNull()?.takeIf { it in 0..11 } ?: return null
                val bass = fields[4].toIntOrNull()?.takeIf { it in 0..11 } ?: return null
                val mask = fields[5].toIntOrNull()?.takeIf { it in 1..0xfff } ?: return null
                if (mask and (1 shl root) == 0 || mask and (1 shl bass) == 0) return null
                val sharps = when (fields[6]) {
                    "0" -> false
                    "1" -> true
                    else -> return null
                }
                val name = fields[7]
                if (name.isEmpty() || name.first() !in 'A'..'G' || name.any { it.isWhitespace() }) return null

                if (bar == bars.size) {
                    if (phase != 0f) return null
                    bars.add(mutableListOf())
                } else {
                    if (bar != bars.lastIndex) return null
                    val previous = bars.last().last()
                    if (metre != previous.metre || phase <= previous.phase) return null
                }
                bars.last().add(ChordCue(bar, metre, phase, root, bass, mask, sharps, name))
            }
            return ChordChart(bars)
        }
    }
}
