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
            t = if (t.mix.size < 2 || r.nextBoolean()) t.toggle(styles.random(r)) else t.divided(r.nextInt(t.mix.size - 1), r.nextFloat() * 1.4f - 0.2f)
            assertTrue(t.mix.size <= Tuning.MAX_STYLES)
            assertEquals(if (t.empty) 0.0 else 1.0, t.sum(), 1e-3)
            assertTrue(t.mix.toString(), t.mix.all { it.weight > Tuning.MIN_SHARE - 1e-3f })
            assertEquals(if (t.empty) 0 else 100, t.percents().sum())
        }
    }

    @Test
    fun evenTheLastStyleCanGo() {
        val nothing = Tuning.of("techno" to 1).toggle("techno")
        assertTrue(nothing.empty)
        assertEquals(Tuning.EMPTY, nothing)
        assertEquals(Tuning.of("dub" to 1), nothing.toggle("dub"))
    }

    @Test
    fun industrialCanJoinTechnoAndSurviveSavingTheMix() {
        assertTrue(Inspiration.circles.any { "industrial" in it && "techno" in it })
        val industrial = Tuning.of("industrial" to 1)
        val mix = industrial.toggle("techno").divided(0, 0.6f)
        assertEquals(listOf(60, 40), mix.percents())
        val restored = checkNotNull(Tuning.from(JSONObject(mix.toJson().toString())))
        assertEquals(mix, restored)
        assertEquals(industrial, restored.toggle("techno"))
    }

    @Test
    fun aDivideMovesOnlyItsNeighbours() {
        val t = Tuning.of("a" to 50, "b" to 30, "c" to 20)
        assertEquals(listOf(20, 60, 20), t.divided(0, 0.2f).percents())
        assertEquals(listOf(50, 45, 5), t.divided(1, 0.9f).percents())
        assertEquals(listOf(50, 5, 45), t.divided(1, -1f).percents())
        val least = Tuning.of("a" to 90, "b" to 5, "c" to 5)
        assertEquals(least.percents(), least.divided(1, 0.3f).percents())
    }

    @Test
    fun newcomersKeepTheProportionsOfTheOthers() {
        val t = Tuning.of("a" to 60, "b" to 40).toggle("c")
        assertEquals(1 / 3f, t.share("c"), 1e-4f)
        assertEquals(1.5f, t.share("a") / t.share("b"), 1e-3f)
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
            t = t.divided(random.nextInt(t.mix.size - 1), random.nextFloat())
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
