package cz.garon.musicgenerator.model

import org.json.JSONArray
import org.json.JSONObject
import kotlin.math.abs

/** Sliders from 0 to 1. The order is the one the engine expects. */
enum class Dial {
    Energy, Dance, Acoustic, Harmony, Melody, Density, Brightness, Improvisation, Variety, Surprise, Reverb, Bass, Swing
}

/** The engine uses this order. Saved tunings use the stable ids. */
enum class BandPart(val id: String) {
    Drums("drums"), Bass("bass"), Backing("backing"), Lead("lead"), Harmony("harmony")
}

data class Share(val style: String, val weight: Float)

/**
 * Everything the listener can set. Whatever is not set is automatic: the engine picks it to fit the styles.
 */
data class Tuning(
    val mix: List<Share>,
    val bpm: Int = 0,
    val mood: Int = AUTO,
    val rhythm: Int = AUTO,
    val dials: Map<Dial, Float> = emptyMap(),
    val morph: Int = 0,
    val key: Int = AUTO,
    val mode: Int = AUTO,
    val metre: Int = AUTO,
    val families: Int = 0,
    val band: Map<BandPart, String> = emptyMap(),
) {
    init {
        require(mix.isNotEmpty())
    }

    fun has(style: String) = mix.any { it.style == style }

    fun share(style: String) = mix.firstOrNull { it.style == style }?.weight ?: 0f

    /** Adds a style with a fair share, or takes it away. The last one stays. */
    fun toggle(style: String): Tuning = when {
        has(style) -> if (mix.size == 1) this else copy(mix = normal(mix.filter { it.style != style }))
        mix.size >= MAX_STYLES -> this
        else -> {
            val part = 1f / (mix.size + 1)
            copy(mix = normal(mix.map { it.copy(weight = it.weight * (1 - part)) } + Share(style, part)))
        }
    }

    /** Sets the share of one style; the others keep their proportions. */
    fun withShare(style: String, share: Float): Tuning {
        if (mix.size < 2 || !has(style)) return this
        val part = share.coerceIn(MIN_SHARE, 1 - MIN_SHARE * (mix.size - 1))
        val others = normal(mix.filter { it.style != style }, 1 - part).associateBy { it.style }
        return copy(mix = mix.map { others[it.style] ?: it.copy(weight = part) })
    }

    /** Moves the border between two neighbours; the rest of the mix does not change. */
    fun moveBorder(index: Int, by: Float): Tuning {
        if (index < 0 || index + 1 >= mix.size) return this
        val a = mix[index]
        val b = mix[index + 1]
        val sum = a.weight + b.weight
        val left = (a.weight + by).coerceIn(minOf(MIN_SHARE, sum / 2), maxOf(sum - MIN_SHARE, sum / 2))
        return copy(mix = mix.toMutableList().also {
            it[index] = a.copy(weight = left)
            it[index + 1] = b.copy(weight = sum - left)
        })
    }

    /** Whole percents that add up to a hundred. */
    fun percents(): List<Int> {
        val raw = mix.map { it.weight * 100 }
        val whole = raw.map { it.toInt() }.toMutableList()
        raw.indices.sortedByDescending { raw[it] - whole[it] }.take((100 - whole.sum()).coerceAtLeast(0)).forEach { whole[it]++ }
        return whole
    }

    fun with(dial: Dial, value: Float?) = copy(dials = if (value == null) dials - dial else dials + (dial to value.coerceIn(0f, 1f)))

    /** A part can keep its own style even when that style leaves the mix. Null lets the composer choose. */
    fun withPart(part: BandPart, style: String?): Tuning =
        copy(band = if (style.isNullOrBlank()) band - part else band + (part to style))

    /** How many things besides the styles are set by hand. */
    val handmade: Int
        get() = dials.size + band.size + listOf(bpm > 0, mood >= 0, rhythm >= 0, morph > 0, key >= 0, mode >= 0, metre >= 0, families != 0).count { it }

    /** Only the styles stay, the rest is automatic again. */
    fun automatic() = Tuning(mix)

    fun params(indexOf: (String) -> Int): FloatArray = floatArrayOf(bpm.toFloat(), mood.toFloat(), rhythm.toFloat()) +
        Dial.entries.map { dials[it] ?: -1f } +
        floatArrayOf(morph.toFloat(), key.toFloat(), mode.toFloat(), metre.toFloat(), families.toFloat()) +
        BandPart.entries.map { (band[it]?.let(indexOf)?.coerceAtLeast(AUTO) ?: AUTO).toFloat() }

    fun toJson(): JSONObject = JSONObject().apply {
        // Keep v1's units, but scale in Double without rounding. Even a small change can alter the notes.
        put("mix", JSONArray().also { a -> mix.forEach { a.put(JSONObject().put("s", it.style).put("w", it.weight * SCALE)) } })
        if (bpm > 0) put("bpm", bpm)
        if (mood >= 0) put("mood", mood)
        if (rhythm >= 0) put("rhythm", rhythm)
        if (dials.isNotEmpty()) put("dials", JSONObject().also { o -> dials.forEach { (d, x) -> o.put(d.name, x * SCALE) } })
        if (morph > 0) put("morph", morph)
        if (key >= 0) put("key", key)
        if (mode >= 0) put("mode", mode)
        if (metre >= 0) put("metre", metre)
        if (families != 0) put("families", families)
        if (band.isNotEmpty()) put("band", JSONObject().also { o -> band.forEach { (part, style) -> o.put(part.id, style) } })
    }

    companion object {
        private const val SCALE = 1000.0
        const val AUTO = -1
        const val MAX_STYLES = 5
        const val MIN_SHARE = 0.05f
        const val MIN_BPM = 50
        const val MAX_BPM = 200

        fun of(vararg styles: Pair<String, Int>) = Tuning(normal(styles.map { Share(it.first, it.second.toFloat()) }))

        private fun JSONObject.scaled(name: String) = (optDouble(name, Double.NaN) / SCALE).toFloat().takeIf { it.isFinite() }

        /** Null when nothing usable is in it, e.g. after styles were removed in an update. */
        fun from(o: JSONObject, known: (String) -> Boolean = { true }): Tuning? {
            val list = o.optJSONArray("mix") ?: return null
            val mix = (0 until list.length()).asSequence().mapNotNull { i ->
                val x = list.optJSONObject(i) ?: return@mapNotNull null
                val weight = x.scaled("w") ?: return@mapNotNull null
                Share(x.optString("s"), weight).takeIf { it.style.isNotBlank() && known(it.style) && weight > 0f && weight <= 1f }
            }.distinctBy { it.style }.take(MAX_STYLES).toList()
            if (mix.isEmpty()) return null
            // Normalising twice can move a valid share by one float step. Repair only incomplete or invalid mixes.
            val balanced = abs(mix.sumOf { it.weight.toDouble() } - 1.0) < 1e-4 && mix.all { it.weight >= MIN_SHARE * 0.999f }
            val dials = o.optJSONObject("dials")
            val band = o.optJSONObject("band")
            return Tuning(
                mix = if (balanced) mix else normal(mix),
                bpm = o.optInt("bpm", 0).let { if (it == 0) 0 else it.coerceIn(MIN_BPM, MAX_BPM) },
                mood = o.optInt("mood", AUTO).coerceIn(AUTO, 7),
                rhythm = o.optInt("rhythm", AUTO).coerceIn(AUTO, 3),
                dials = buildMap {
                    for (dial in Dial.entries) dials?.scaled(dial.name)?.let { put(dial, it.coerceIn(0f, 1f)) }
                },
                morph = o.optInt("morph", 0).coerceIn(0, 32),
                key = o.optInt("key", AUTO).coerceIn(AUTO, 11),
                mode = o.optInt("mode", AUTO).coerceIn(AUTO, 11),
                metre = o.optInt("metre", AUTO).takeIf { it in listOf(3, 4, 6, 7) } ?: AUTO,
                families = o.optInt("families", 0).coerceAtLeast(0),
                band = buildMap {
                    for (part in BandPart.entries) {
                        val style = band?.opt(part.id) as? String ?: continue
                        if (style.isNotBlank() && known(style)) put(part, style)
                    }
                },
            )
        }

        /** Scales the shares to the given sum; nobody gets less than the smallest share that can be heard. */
        private fun normal(mix: List<Share>, total: Float = 1f): List<Share> {
            val least = minOf(MIN_SHARE, total / mix.size)
            var small = emptySet<String>()
            while (true) {
                val big = mix.filter { it.style !in small }
                val sum = big.sumOf { it.weight.toDouble() }.toFloat()
                val room = total - least * small.size
                val out = mix.map { it.copy(weight = if (it.style in small) least else if (sum > 0) it.weight / sum * room else room / big.size) }
                val more = out.filter { it.style !in small && it.weight < least * 0.999f }.map { it.style }
                if (more.isEmpty()) return out
                small = small + more
            }
        }
    }
}
