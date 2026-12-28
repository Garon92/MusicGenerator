package cz.garon.musicgenerator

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
    fun industrialCanJoinTechnoAndSurviveSavingTheMix() {
        assertTrue(Inspiration.circles.any { "industrial" in it && "techno" in it })
        val industrial = Tuning.of("industrial" to 1)
        val mix = industrial.toggle("techno").withShare("techno", 0.4f)
        assertEquals(listOf(60, 40), mix.percents())
        val restored = checkNotNull(Tuning.from(JSONObject(mix.toJson().toString())))
        assertEquals(mix, restored)
        assertEquals(industrial, restored.toggle("techno"))
    }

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
    fun importingOldTuningKeepsOnlyItsShares() {
        val old = duo.toJson().put("bpm", 124).put("mood", 3).put("rhythm", 1)
            .put("dials", JSONObject().put("Energy", 850)).put("morph", 8).put("key", 9)
            .put("mode", 5).put("metre", 7).put("families", 123)
            .put("band", JSONObject().put("lead", "swing"))
        val restored = Tuning.from(JSONObject(old.toString()))!!
        assertEquals(duo, restored)
        assertEquals(setOf("mix"), restored.toJson().keys().asSequence().toSet())
        assertEquals(Tuning.of("techno" to 1), restored.toggle("swing"))
    }

    @Test
    fun savesEveryBitOfTheWeights() {
        val random = Random(31)
        var t = duo.toggle("house").toggle("folk").toggle("piano")
        repeat(100) {
            t = t.withShare(t.mix.random(random).style, random.nextFloat())
            val restored = Tuning.from(JSONObject(t.toJson().toString()))!!
            assertEquals(t.mix.map { it.weight.toBits() }, restored.mix.map { it.weight.toBits() })
        }
    }

    @Test
    fun skipsNonFiniteControlsAndRepairsRemainingShares() {
        val json = JSONObject(
            """{"mix":[{"s":"a","w":"NaN"},{"s":"b","w":"Infinity"},{"s":"c","w":200}],
                "dials":{"Energy":"NaN","Dance":"Infinity","Swing":400}}""",
        )
        assertEquals(Tuning.of("c" to 1), Tuning.from(json))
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
        assertEquals(Tuning.of("swing" to 1), t)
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

    @Test
    fun inspirationKeepsTheOnlyAvailableGenre() {
        val only = Tuning.of("techno" to 1)
        assertEquals(only, Inspiration.next(listOf("techno"), only, Random(12)))
    }
}
