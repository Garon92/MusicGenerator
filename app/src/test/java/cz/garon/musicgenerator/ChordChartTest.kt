package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.ChordChart
import cz.garon.musicgenerator.model.ChordCue
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class ChordChartTest {
    private fun notes(vararg pitches: Int) = pitches.fold(0) { mask, pc -> mask or (1 shl pc) }

    private fun row(
        bar: Int = 0, phase: Float = 0f, metre: Int = 4, root: Int = 0, bass: Int = root,
        mask: Int = notes(0, 4, 7), sharp: Int = 0, name: String = "C",
    ) = "$bar\t$metre\t$phase\t$root\t$bass\t$mask\t$sharp\t$name"

    private fun chart(vararg rows: String) = requireNotNull(ChordChart.from(arrayOf(*rows)))

    @Test
    fun theExactBoundaryBelongsToTheNewChordEvenInOddMetres() {
        val split = 3f / 7f
        val chart = chart(
            row(metre = 3), row(1, metre = 4), row(2, metre = 6),
            row(3, metre = 7), row(3, split, 7, bass = 4, name = "C/E"), row(3, 0.75f, 7, bass = 7, name = "C/G"),
        )
        assertEquals(listOf(3, 4, 6, 7), chart.bars.map { it.first().metre })
        val bar = chart.bars.last()
        assertEquals(bar[0], chart.at(3, Float.fromBits(split.toBits() - 1)))
        assertEquals(bar[1], chart.at(3, split))
        assertEquals(bar[1], chart.at(3, 0.74f))
        assertEquals(bar[2], chart.at(3, 0.75f))
        assertEquals(bar[2], chart.at(3, 1f))
        assertEquals(bar[2], chart.next(bar[1]))
        assertEquals(chart.bars.first().first(), chart.at(-1, 0.8f))
        assertEquals(bar[2], chart.at(4, 0f))
    }

    @Test
    fun nextIgnoresRepeatsAndSpellingButRecognisesBassTonesAndRootChanges() {
        val major = notes(10, 2, 5)
        val sixth = notes(10, 2, 5, 7)
        val chart = chart(
            row(0, root = 10, mask = major, name = "B♭"),
            row(0, 0.5f, root = 10, mask = major, name = "B♭"),
            row(1, root = 10, mask = major, sharp = 1, name = "A♯"),
            row(2, root = 10, mask = major, name = "B♭"),
            row(2, 0.5f, root = 10, bass = 2, mask = major, name = "B♭/D"),
            row(3, root = 10, bass = 2, mask = sixth, name = "B♭6/D"),
            row(4, root = 7, bass = 2, mask = sixth, name = "Gm7/D"),
            row(5, root = 7, bass = 2, mask = sixth, name = "Gm7/D"),
        )
        val inversion = chart.at(2, 0.5f)
        val addedTone = chart.at(3, 0f)
        val newRoot = chart.at(4, 0f)
        assertEquals(inversion, chart.next(chart.at(0, 0f)))
        assertEquals(addedTone, chart.next(inversion))
        assertEquals(newRoot, chart.next(addedTone))
        assertNull(chart.next(newRoot))
        assertNull(chart.next(chart.at(5, 0f)))
    }

    @Test
    fun onlyPitchNamesChangeInCzechSymbols() {
        val examples = mapOf(
            "B" to "H", "B♭" to "B", "B♭6/9/B" to "B6/9/H", "Bm7♭5/B♭" to "Hm7♭5/B",
            "B7♭9/F♯" to "H7♭9/F♯", "D♭6/9" to "D♭6/9", "C♯7♯9/B" to "C♯7♯9/H",
        )
        for ((english, czech) in examples) {
            assertEquals(english, ChordCue.label(english, true))
            assertEquals(czech, ChordCue.label(english, false))
        }
    }

    @Test
    fun tonesWrapAroundTheOctaveAndIncludeAnExtraBassJustOnce() {
        val flat = chart(row(root = 10, bass = 11, mask = notes(10, 11, 2, 5), name = "B♭/B")).at(0, 0f)
        assertEquals("B♭/B", flat.label(true))
        assertEquals("B/H", flat.label(false))
        assertEquals(listOf("B♭", "B", "D", "F"), flat.tones(true))
        assertEquals(listOf("B", "H", "D", "F"), flat.tones(false))
        val sharp = chart(row(root = 6, bass = 10, mask = notes(6, 10, 1, 4), sharp = 1, name = "F♯7/A♯")).at(0, 0f)
        assertEquals(listOf("F♯", "A♯", "C♯", "E"), sharp.tones(false))
        assertEquals(sharp.tones(false), sharp.tones(true))
    }

    @Test
    fun rejectsMissingBarsUnorderedChangesAndMixedMetresWithinOneBar() {
        assertNull(ChordChart.from(emptyArray()))
        assertNull(ChordChart.from(arrayOf(row(1))))
        assertNull(ChordChart.from(arrayOf(row(), row(2))))
        assertNull(ChordChart.from(arrayOf(row(), row(1), row())))
        assertNull(ChordChart.from(arrayOf(row(), row(1, 0.2f))))
        assertNull(ChordChart.from(arrayOf(row(), row(0, 0.5f), row(0, 0.5f))))
        assertNull(ChordChart.from(arrayOf(row(), row(0, 0.5f), row(0, 0.2f))))
        assertNull(ChordChart.from(arrayOf(row(), row(0, 0.5f, 3))))
    }

    @Test
    fun rejectsBrokenFieldsAndIncompleteMasks() {
        val bad = listOf(
            "", "0\t4", row() + "\textra", row(bar = -1), row(metre = 5), row(root = -1), row(bass = 12),
            row(phase = -0.1f), row(phase = 1f), row(phase = Float.NaN), row(phase = Float.POSITIVE_INFINITY),
            row(mask = 0), row(mask = 4097), row(mask = notes(4, 7)), row(bass = 5, name = "C/F"),
            row(sharp = 2), row(name = ""), row(name = "H"),
        )
        for (invalid in bad) assertNull(invalid, ChordChart.from(arrayOf(invalid)))
    }
}
