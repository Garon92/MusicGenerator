package cz.garon.musicgenerator.model

import kotlin.math.abs
import kotlin.math.ln
import kotlin.math.roundToInt
import kotlin.random.Random

enum class RadioMode { Nearby, Explore, Focus }

private val focusDials = listOf(Dial.Energy, Dial.Density, Dial.Melody, Dial.Surprise)

val Tuning.canFocus get() = focusDials.any { it !in dials }

/** The three previews are actual future settings. Only the next one is sent to the composer. */
data class RadioSession(
    val mode: RadioMode,
    val bars: Int,
    val home: Tuning,
    val upcoming: List<Tuning>,
    val steps: Int,
    val base: Tuning = home,
)

/** Plans the next moves from the same natural tempos and traits the composer uses. */
internal class RadioPlanner(
    private val styles: List<String>,
    private val automatic: (Tuning) -> FloatArray,
    private val random: Random = Random.Default,
) {
    private val profiles by lazy { styles.associateWith { automatic(Tuning.of(it to 100)) } }
    private val recent = ArrayDeque<String>()

    fun start(home: Tuning, mode: RadioMode, bars: Int, current: Tuning = home): RadioSession {
        require(mode != RadioMode.Focus || home.canFocus)
        require(bars in listOf(8, 16, 32, 64))
        recent.clear()
        // When changing stations, keep the mix reached so far but let go of
        // Focus's temporary dials. Restore always returns to the first home.
        val base = home.copy(mix = current.mix)
        val session = RadioSession(mode, bars, home, emptyList(), 0, base)
        val preview = buildList {
            repeat(3) { add(next(session, it, lastOrNull() ?: base)) }
        }
        return session.copy(upcoming = preview)
    }

    fun advance(s: RadioSession): RadioSession = s.copy(
        steps = s.steps + 1,
        upcoming = s.upcoming.drop(1) + next(s, s.steps + s.upcoming.size, s.upcoming.last()),
    )

    private fun next(s: RadioSession, step: Int, previous: Tuning): Tuning = when (s.mode) {
        RadioMode.Nearby -> when (step % 4) {
            0 -> blend(s.base, guest(s.base, nearby = true), 20)
            1 -> blend(s.base, previous.mix.last().style, 36)
            2 -> blend(s.base, previous.mix.last().style, 17)
            else -> s.base
        }
        RadioMode.Explore -> if (step % 2 == 0) {
            blend(previous, guest(previous, nearby = false), 32)
        } else {
            // The guest becomes the next anchor. Keep the old lead audible as a link.
            val guest = previous.mix.last().style
            val anchor = previous.mix.dropLast(1).maxBy { it.weight }.style
            previous.copy(mix = Tuning.of(guest to 65, anchor to 35).mix)
        }
        RadioMode.Focus -> focus(s.base, step)
    }

    private fun guest(t: Tuning, nearby: Boolean): String {
        val anchor = t.mix.maxBy { it.weight }.style
        val peers = Inspiration.circles.filter { anchor in it }.flatten().toSet()
        val available = styles.filterNot(t::has)
        val neighbours = available.filter { it in peers }
        // Nearby stays within the anchor's musical circle. Explore can cross
        // into a new one, favouring an easy tempo and energy transition.
        val pool = if (nearby && neighbours.isNotEmpty()) neighbours else available
        val memory = recent.takeLast((pool.size - 2).coerceIn(1, 8))
        val fresh = pool.filterNot { it in memory }.ifEmpty {
            listOf(recent.first { it in pool })
        }
        val a = profiles.getValue(anchor)
        val choice = fresh.minBy { id ->
            val b = profiles.getValue(id)
            val tempo = if (t.bpm == 0) abs(ln(a[0] / b[0])) else 0f
            val distance = 6f * tempo + abs(a[1] - b[1]) + 0.6f * abs(a[2] - b[2]) + 0.35f * abs(a[3] - b[3])
            distance + (if (id in peers) 0f else 0.65f) + random.nextFloat() * 1.65f
        }
        recent.remove(choice)
        recent.addLast(choice)
        if (recent.size > 8) recent.removeFirst()
        return choice
    }

    private fun blend(t: Tuning, guest: String, share: Int): Tuning {
        val base = t.mix.sortedByDescending { it.weight }.take(Tuning.MAX_STYLES - 1)
        val anchor = base.first()
        // Reserve enough for the home style to remain the tempo reference.
        val others = base.drop(1)
        val available = 100 - share
        val rest = ((1 - anchor.weight) * available).roundToInt()
            .coerceIn(5 * others.size, available - share - 2)
        val accent = when (others.size) {
            0 -> 0
            1 -> minOf(rest, (available - 1) / 2)
            else -> rest
        }
        val weights = others.sumOf { it.weight.toDouble() }
        var remaining = accent
        val shares = buildList {
            add(anchor.style to available - accent)
            others.forEachIndexed { index, part ->
                val max = minOf(available - accent - 1, remaining - (others.lastIndex - index) * 5)
                val amount = if (index == others.lastIndex) remaining else (accent * part.weight / weights).roundToInt().coerceIn(5, max)
                remaining -= amount
                add(part.style to amount)
            }
            add(guest to share)
        }
        return t.copy(mix = Tuning.of(*shares.toTypedArray()).mix)
    }

    private fun focus(home: Tuning, step: Int): Tuning {
        val defaults = automatic(home)
        // Settle in over two phrases, then breathe in longer, shallow waves.
        val wave = floatArrayOf(0.6f, 0.86f, 1f, 0.84f, 0.54f, 0.24f, 0f, 0.2f, 0.48f, 0.74f)
        val w = wave[if (step < 2) step else 2 + (step - 2) % (wave.size - 2)]
        val amount = if (step == 0) 0.55f else 1f
        var result = home
        for (dial in focusDials) {
            if (dial in home.dials) continue
            val raw = defaults[1 + dial.ordinal]
            val target = when (dial) {
                Dial.Energy -> raw * (0.62f + 0.24f * w)
                Dial.Density -> raw * (0.64f + 0.22f * w)
                Dial.Melody -> minOf(raw, 0.5f) * (0.48f + 0.22f * w)
                else -> minOf(raw, 0.15f) * (0.25f + 0.35f * w)
            }
            result = result.with(dial, raw + amount * (target - raw))
        }
        return result
    }
}
