package cz.garon.musicgenerator

import cz.garon.musicgenerator.model.BandPart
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
    private val catalog = listOf("dub", "folk", "techno", "swing", "film")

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
        assertEquals(t, back)
        assertEquals(duo, Tuning.from(duo.toJson()))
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
            assertEquals(t.params(catalog::indexOf).map { it.toBits() }, restored.params(catalog::indexOf).map { it.toBits() })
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
        val t = duo.copy(bpm = 100, morph = 4, key = 1, mode = 2, metre = 3, families = 4, dials = mapOf(Dial.Improvisation to 0.5f))
            .withPart(BandPart.Harmony, "swing")
            .withPart(BandPart.Bass, "dub")
            .withPart(BandPart.Lead, "film")
            .withPart(BandPart.Backing, "folk")
            .withPart(BandPart.Drums, "techno")
        val p = t.params(catalog::indexOf)
        assertEquals(26, p.size)
        assertEquals(0.5f, p[10])
        assertEquals(listOf(4f, 1f, 2f, 3f, 4f), p.slice(16..20))
        assertEquals(listOf(2f, 0f, 1f, 4f, 3f), p.takeLast(5))
        assertEquals(List(5) { -1f }, duo.params(catalog::indexOf).takeLast(5))
        val partial = duo.withPart(BandPart.Lead, "gone").withPart(BandPart.Bass, "dub")
        assertEquals(listOf(-1f, 0f, -1f, -1f, -1f), partial.params(catalog::indexOf).takeLast(5))
    }

    @Test
    fun individualPartsSurviveRemovingTheirStylesFromTheMix() {
        val locked = duo.withPart(BandPart.Drums, "techno").withPart(BandPart.Bass, "dub")
        assertEquals(duo.mix, locked.mix)
        assertEquals(2, locked.handmade)
        val changed = locked.toggle("techno").toggle("film").withShare("film", 0.65f)
        assertFalse(changed.has("techno"))
        assertEquals(locked.band, changed.band)
        val solo = changed.withPart(BandPart.Bass, null).withPart(BandPart.Drums, "folk")
        assertEquals(mapOf(BandPart.Drums to "folk"), solo.band)
        assertEquals(1, solo.handmade)
        assertEquals(changed.automatic(), solo.withPart(BandPart.Drums, null))
    }

    @Test
    fun bandUsesStableNamesAndDropsOnlyInvalidAssignments() {
        val saved = JSONObject("""{"drums":"techno","bass":"dub","backing":"folk","lead":"film","harmony":"swing"}""")
        val t = Tuning.from(duo.toJson().put("band", saved), catalog::contains)!!
        assertEquals(5, t.handmade)
        val restored = JSONObject(t.toJson().toString()).getJSONObject("band")
        assertEquals(5, restored.length())
        for (key in listOf("drums", "bass", "backing", "lead", "harmony")) {
            assertEquals(saved.getString(key), restored.getString(key))
        }
        val damaged = JSONObject("""{"drums":"removed","bass":"dub","backing":42,"lead":null,"harmony":" ","newPart":"folk"}""")
        val repaired = Tuning.from(duo.toJson().put("band", damaged)) { it != "removed" }
        assertEquals(duo.withPart(BandPart.Bass, "dub"), repaired)
        assertEquals(duo, Tuning.from(duo.toJson().put("band", 12)))
        assertFalse(duo.toJson().has("band"))
    }

    @Test
    fun automaticKeepsOnlyStyles() {
        val t = duo.copy(bpm = 100, mood = 2, dials = mapOf(Dial.Bass to 1f)).withPart(BandPart.Bass, "dub")
        assertEquals(4, t.handmade)
        assertEquals(0, t.automatic().handmade)
        assertEquals(duo, t.automatic())
    }

    @Test
    fun inspirationIsVariedAndNeverRepeatsWhatPlays() {
        val styles = READY_MADE.flatMap { it.tuning.mix.map { s -> s.style } }.distinct()
        val r = Random(7)
        val initial = duo.withPart(BandPart.Drums, "techno").withPart(BandPart.Lead, "folk")
        var t = initial
        val seen = mutableSetOf<Set<String>>()
        repeat(500) {
            val n = Inspiration.next(styles, t, r)
            assertFalse(n.mix.map { it.style }.toSet() == t.mix.map { it.style }.toSet())
            assertTrue(n.mix.all { it.style in styles })
            assertEquals(initial.band, n.band)
            seen += n.mix.map { it.style }.toSet()
            t = n
        }
        assertTrue("only ${seen.size} mixtures", seen.size > 150)
    }

    @Test
    fun inspirationKeepsLocksEvenWhenNoOtherMixIsAvailable() {
        val only = Tuning.of("techno" to 1).copy(morph = 8).withPart(BandPart.Harmony, "folk")
        assertEquals(only, Inspiration.next(listOf("techno"), only, Random(12)))
    }
}
