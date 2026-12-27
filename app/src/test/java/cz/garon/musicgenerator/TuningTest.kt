package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.Dial
import cz.garon.musicgenerator.model.Inspiration
import cz.garon.musicgenerator.model.READY_MADE
import cz.garon.musicgenerator.model.Tuning
import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import kotlin.random.Random

class TuningTest {
    private val duo = Tuning.of("techno" to 70, "swing" to 30)

    private fun Tuning.sum() = mix.sumOf { it.weight.toDouble() }

    @Test
    fun sharesAlwaysAddUp() {
        var t = duo
        val r = Random(1)
        val styles = listOf("techno", "swing", "house", "folk", "metal", "dub", "piano")
        repeat(5000) {
            t = when (r.nextInt(3)) {
                0 -> t.toggle(styles.random(r))
                1 -> t.withShare(t.mix.random(r).style, r.nextFloat() * 1.4f - 0.2f)
                else -> t.moveBorder(r.nextInt(-1, 6), r.nextFloat() * 2 - 1)
            }
            assertEquals(1.0, t.sum(), 1e-3)
            assertTrue(t.mix.size in 1..Tuning.MAX_STYLES)
            assertTrue(t.mix.toString(), t.mix.all { it.weight > Tuning.MIN_SHARE - 1e-3f })
            assertEquals(100, t.percents().sum())
        }
    }

    @Test
    fun lastStyleStays() = assertEquals(listOf("techno"), Tuning.of("techno" to 1).toggle("techno").mix.map { it.style })

    @Test
    fun othersKeepTheirProportions() {
        val t = Tuning.of("a" to 50, "b" to 30, "c" to 20).withShare("a", 0.2f)
        assertEquals(0.2f, t.share("a"), 1e-4f)
        assertEquals(1.5f, t.share("b") / t.share("c"), 1e-3f)
    }

    @Test
    fun borderTouchesOnlyNeighbours() {
        val t = Tuning.of("a" to 50, "b" to 30, "c" to 20).moveBorder(0, -0.1f)
        assertEquals(0.4f, t.share("a"), 1e-4f)
        assertEquals(0.4f, t.share("b"), 1e-4f)
        assertEquals(0.2f, t.share("c"), 1e-4f)
    }

    @Test
    fun survivesSaving() {
        val t = duo.copy(bpm = 124, mood = 3, rhythm = 1, dials = mapOf(Dial.Energy to 0.8f, Dial.Swing to 0f), morph = 8, key = 9, mode = 5, metre = 7, families = 0b1010)
        val back = Tuning.from(JSONObject(t.toJson().toString()))!!
        assertEquals(t.params().toList(), back.params().toList())
        assertEquals(t.mix.map { it.style }, back.mix.map { it.style })
        assertEquals(0.7f, back.share("techno"), 1e-3f)
        assertEquals(duo.params().toList(), Tuning.from(duo.toJson())!!.params().toList())
    }

    @Test
    fun savesEveryBitOfTheWeightsAndDials() {
        val random = Random(31)
        var t = duo.toggle("house").toggle("folk").toggle("piano")
        repeat(100) {
            t = t.withShare(t.mix.random(random).style, random.nextFloat())
                .copy(dials = Dial.entries.associateWith { random.nextFloat() })
            val restored = Tuning.from(JSONObject(t.toJson().toString()))!!
            assertEquals(t.mix.map { it.weight.toBits() }, restored.mix.map { it.weight.toBits() })
            assertEquals(t.params().map { it.toBits() }, restored.params().map { it.toBits() })
        }
    }

    @Test
    fun skipsNonFiniteControlsAndRepairsRemainingShares() {
        val json = JSONObject(
            """{"mix":[{"s":"a","w":"NaN"},{"s":"b","w":"Infinity"},{"s":"c","w":200}],
                "dials":{"Energy":"NaN","Dance":"Infinity","Swing":400}}""",
        )
        assertEquals(Tuning.of("c" to 1).with(Dial.Swing, 0.4f), Tuning.from(json))
    }

    @Test
    fun forgetsStylesThatAreGone() {
        assertEquals(1f, Tuning.from(duo.toJson()) { it == "swing" }!!.share("swing"), 1e-4f)
        assertNull(Tuning.from(duo.toJson()) { false })
    }

    @Test
    fun refusesNonsense() {
        val t = Tuning.from(JSONObject("""{"mix":[{"s":"techno","w":-5},{"s":"swing","w":300},{"s":"swing","w":300}],"bpm":9999,"mood":77,"metre":5,"dials":{"Energy":5000}}"""))!!
        assertEquals(listOf("swing"), t.mix.map { it.style })
        assertEquals(Tuning.MAX_BPM, t.bpm)
        assertEquals(7, t.mood)
        assertEquals(Tuning.AUTO, t.metre)
        assertEquals(1f, t.dials[Dial.Energy])
    }

    @Test
    fun parametersKeepTheOrderOfTheEngine() {
        val p = duo.copy(bpm = 100, morph = 4, key = 1, mode = 2, metre = 3, families = 4, dials = mapOf(Dial.Improvisation to 0.5f)).params()
        assertEquals(21, p.size)
        assertEquals(0.5f, p[10])
        assertEquals(listOf(4f, 1f, 2f, 3f, 4f), p.takeLast(5))
    }

    @Test
    fun automaticKeepsOnlyStyles() {
        val t = duo.copy(bpm = 100, mood = 2, dials = mapOf(Dial.Bass to 1f))
        assertEquals(3, t.handmade)
        assertEquals(0, t.automatic().handmade)
        assertEquals(duo.mix, t.automatic().mix)
    }

    @Test
    fun inspirationIsVariedAndNeverRepeatsWhatPlays() {
        val styles = READY_MADE.flatMap { it.tuning.mix.map { s -> s.style } }.distinct()
        val r = Random(7)
        var t = duo
        val seen = mutableSetOf<Set<String>>()
        repeat(500) {
            val n = Inspiration.next(styles, t, r)
            assertFalse(n.mix.map { it.style }.toSet() == t.mix.map { it.style }.toSet())
            assertTrue(n.mix.all { it.style in styles })
            seen += n.mix.map { it.style }.toSet()
            t = n
        }
        assertTrue("only ${seen.size} mixtures", seen.size > 150)
    }
}
