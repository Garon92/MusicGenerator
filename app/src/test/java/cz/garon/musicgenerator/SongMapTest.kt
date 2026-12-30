package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.MixPart
import cz.garon.musicgenerator.model.SongMap
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class SongMapTest {
    private fun bar(section: Char, number: Int, seconds: Double, way: Char = '-', third: Int = -1, second: Int = 8) =
        doubleArrayOf(section.code.toDouble(), number.toDouble(), seconds, 0.62, 240.0 / seconds, 1.3, 4.0, 3.0, second.toDouble(), third.toDouble(), way.code.toDouble())

    @Test
    fun exportChecksAllBarsAndOnlyThePartsThatWillBeHeard() {
        val map = requireNotNull(SongMap.from(bar('i', 0, 3.0) + bar('a', 0, 2.0).apply { this[6] = 8.0 }))
        val mix = ListeningMix().toggleMute(MixPart.Backing)
        assertEquals(true, map.audible(mix))
        assertEquals(false, map.audible(mix.withLevel(MixPart.Lead, 0)))
        assertEquals(false, map.audible(mix.toggleSolo(MixPart.Drums)))
        assertEquals(true, map.audible(mix.toggleSolo(MixPart.Backing)))
    }

    @Test
    fun everyBarSaysWhoseItIs() {
        val old = requireNotNull(SongMap.from(bar('i', 0, 3.0) + bar('a', 0, 2.0, 'g') + bar('a', 1, 2.0, 'u') + bar('a', 2, 2.0, 'a')))
        assertEquals(listOf(listOf(3), listOf(8), listOf(3, 8), listOf(3)), old.bars.map { it.owners })
        val band = requireNotNull(SongMap.from(bar('i', 0, 3.0, 'b') + bar('a', 0, 2.0, 'b', third = 5)))
        assertEquals(listOf(listOf(3, 8), listOf(3, 8, 5)), band.bars.map { it.owners })
        assertEquals(emptyList<Int>(), requireNotNull(SongMap.from(bar('i', 0, 3.0, second = -1))).bars.single().owners)
    }

    @Test
    fun usesActualTimeAndKeepsConsecutiveVersesSeparate() {
        val map = requireNotNull(SongMap.from(
            bar('i', 0, 3.0) + bar('a', 0, 2.0) + bar('a', 1, 1.75) + bar('a', 0, 1.0),
        ))
        assertEquals(7750L, map.durationMs)
        assertEquals(listOf(0, 1, 3), map.sections)
        assertEquals(0, map.barAt(-1))
        assertEquals(0, map.barAt(2999))
        assertEquals(1, map.barAt(3000))
        assertEquals(1, map.barAt(map.durationMs / 2))
        assertEquals(2, map.barAt(5000))
        assertEquals(3, map.barAt(map.durationMs))
        assertEquals(3, map.barAt(50000))
        assertEquals(map.durationMs, map.time(map.bars.size))
    }

    @Test
    fun fractionalMillisecondsDoNotAccumulateAtSlowOrOddTempos() {
        val rows = DoubleArray(0)
        val map = requireNotNull(SongMap.from((0 until 172).fold(rows) { r, i -> r + bar('a', i, 240.0 / 172) }))
        assertEquals(240000L, map.durationMs)
        map.bars.forEachIndexed { index, b -> assertEquals(index, map.barAt(b.startMs)) }
    }

    @Test
    fun incompleteOrInvalidRowsDoNotCreateAnUnusableSlider() {
        assertNull(SongMap.from(doubleArrayOf()))
        assertNull(SongMap.from(doubleArrayOf(1.0)))
        assertNull(SongMap.from(bar('a', 0, Double.NaN)))
        assertNull(SongMap.from(bar('a', 0, 0.0)))
    }
}
