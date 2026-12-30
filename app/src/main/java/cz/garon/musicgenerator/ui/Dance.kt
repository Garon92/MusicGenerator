package cz.garon.musicgenerator.ui

import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.exp

/**
 * How the ring moves with the notes. Every note plucks the arc of the genre that plays it, and note by note the ring
 * and its light go over to whoever is just being heard. The numbers are those of the web player (docs/player/orbit.js).
 */
internal class Dance {
    /**
     * What a note does to the string. [push] how far, [wide] in radians, [life] seconds, [run] radians a second along the
     * string, [heat] how much of the ring it claims, [flash] how bright its arc gets, [from] and [to] where on the arc it
     * falls for the lowest and the highest key, [spark] how bright a light it leaves.
     */
    class Kind(
        val push: Float, val wide: Float, val life: Float, val run: Float, val heat: Float, val flash: Float,
        val low: Int, val high: Int, val from: Float, val to: Float, val spark: Float,
    )

    /** [who] of those who play together, by their numbers in the engine. [at] = the place on the arc. */
    class Note(val kind: Kind, val who: Int, val at: Float, val strength: Float, var age: Float) {
        private val fade get() = exp(-age / kind.life) * (.5f + age / .03f).coerceAtMost(1f)
        val far get() = kind.push * strength * fade * cos(CIRCLE * 3.4f * age)
        val open get() = .03f * abs(kind.push) * strength * fade
        val light get() = kind.spark * strength * fade
        val gone get() = kind.run * age
    }

    val notes = ArrayList<Note>()

    /** How much of the ring each of them claims just now. */
    val heat = FloatArray(PLAYERS)

    /** The light of the last note of each, fading fast. */
    val flash = FloatArray(PLAYERS)

    /** How much of what is heard belongs to each. */
    val reign = FloatArray(PLAYERS)

    /** A kick makes the whole ring jump. */
    var jump = 0f
        private set

    /** How much is going on. Opens the strands. */
    var stir = 0f
        private set
    var phase = 0f

    /** Seconds since the beginning. */
    var time = 0f
        private set

    /** The last notes still move the string. */
    val ringing get() = notes.isNotEmpty() || stir > .02f

    fun strike(kind: Int, who: Int, key: Int, strength: Float, age: Float) {
        val it = KINDS[kind]
        heat[who] = (heat[who] + it.heat * strength).coerceAtMost(1.25f)
        flash[who] = maxOf(flash[who], it.flash * (.35f + .65f * strength))
        if (kind == KICK) jump = maxOf(jump, strength)
        if (kind == TUNE) jump = maxOf(jump, .4f * strength)
        val place = ((key - it.low) / (it.high - it.low).toFloat()).coerceIn(0f, 1f)
        notes += Note(it, who, it.from + (it.to - it.from) * place, strength, age)
        if (notes.size > MOST) notes.removeAt(0)
    }

    fun step(seconds: Float) {
        val rest = seconds.coerceIn(.001f, .1f)
        time += rest
        for (who in 0 until PLAYERS) {
            heat[who] *= exp(-rest / .22f)
            flash[who] *= exp(-rest / .15f)
        }
        jump *= exp(-rest / .12f)
        for (note in notes) note.age += rest
        notes.removeAll { it.age > 5 * it.kind.life }
        val sum = heat.sum().coerceAtMost(1f)
        if (sum > .08f) {
            val loud = heat.fold(0f) { all, x -> all + x * x }
            for (who in 0 until PLAYERS) reign[who] += (heat[who] * heat[who] / loud - reign[who]) * (1 - exp(-rest / .09f))
        }
        stir += (sum - stir) * (1 - exp(-rest / .1f))
        phase += rest * (.4f + 1.1f * sum)
    }

    /** A picture that does not move: a moment with everything lit. */
    fun pose(phase: Float) = apply {
        this.phase = phase
        heat.fill(1f)
        flash.fill(.9f)
        reign.fill(.5f)
        stir = .4f
    }

    companion object {
        const val CIRCLE = 2 * PI.toFloat()
        const val PLAYERS = 3
        const val KICK = 0
        const val TUNE = 5
        private const val MOST = 26
        private val KINDS = arrayOf(
            Kind(0f, .5f, .14f, 0f, .4f, .7f, 30, 60, .5f, .5f, 0f),            // kick
            Kind(10f, .42f, .13f, 0f, .38f, .65f, 30, 60, .62f, .62f, .4f),     // snare
            Kind(5f, .08f, .09f, .5f, .04f, .16f, 36, 84, .1f, .9f, .3f),       // hats, cymbals, percussion
            Kind(-26f, .4f, .26f, .7f, .3f, .4f, 28, 55, .1f, .42f, .25f),      // bass
            Kind(24f, .27f, .3f, 1f, .32f, .5f, 45, 82, .22f, .78f, .5f),       // chords
            Kind(58f, .2f, .4f, 1.5f, 1.1f, 1f, 54, 88, .07f, .93f, 1f),        // tune
        )
    }
}
