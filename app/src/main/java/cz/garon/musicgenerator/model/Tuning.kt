package cz.garon.musicgenerator.model

import org.json.JSONArray
import org.json.JSONObject
import kotlin.math.abs

data class Share(val style: String, val weight: Float)

/** Only the chosen genres and their relative weights. The composer supplies the rest. */
data class Tuning(val mix: List<Share>) {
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

    fun toJson(): JSONObject = JSONObject().apply {
        // Keep v1's units, but scale in Double without rounding. Even a small change can alter the notes.
        put("mix", JSONArray().also { a -> mix.forEach { a.put(JSONObject().put("s", it.style).put("w", it.weight * SCALE)) } })
    }

    companion object {
        private const val SCALE = 1000.0
        const val MAX_STYLES = 5
        const val MIN_SHARE = 0.05f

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
            // Older versions also stored manual arrangements. Discard these on
            // every read, including presets and changes within a recording.
            return Tuning(if (balanced) mix else normal(mix))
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
