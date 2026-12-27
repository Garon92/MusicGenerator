package cz.garon.musicgenerator.model

import kotlin.random.Random

/** Mixtures out of the blue: mostly good neighbours, now and then a bold pair. */
object Inspiration {
    // Styles that like each other.
    internal val circles = listOf(
        listOf("house", "deephouse", "disco", "funk", "garage", "soul"),
        listOf("techno", "trance", "electro", "minimal", "ambient", "dub"),
        listOf("synthwave", "synthpop", "electro", "chiptune", "pop", "indie"),
        listOf("lofi", "jazzballad", "neosoul", "downtempo", "bossa", "hiphop"),
        listOf("swing", "blues", "soul", "funk", "fusion", "bossa"),
        listOf("dnb", "fusion", "dubstep", "futurebass", "ambient", "film"),
        listOf("film", "classical", "postrock", "ambient", "minimal", "piano", "metal"),
        listOf("folk", "country", "celtic", "indie", "piano", "bossa"),
        listOf("salsa", "samba", "cumbia", "reggaeton", "afrobeat", "house"),
        listOf("reggae", "dub", "afrobeat", "hiphop", "soul", "downtempo"),
        listOf("rock", "metal", "punk", "indie", "blues", "postrock"),
        listOf("trap", "hiphop", "neosoul", "futurebass", "film"),
        listOf("baroque", "classical", "techno", "synthwave", "minimal"),
        listOf("tango", "jazzballad", "classical", "deephouse", "film"),
        listOf("polka", "swing", "electro", "punk", "folk"),
    )

    fun next(styles: List<String>, now: Tuning, random: Random = Random): Tuning {
        repeat(20) {
            val count = when (random.nextInt(10)) {
                0, 1 -> 1
                in 2..7 -> 2
                else -> 3
            }
            val bold = random.nextInt(4) == 0
            val pool = (if (bold) styles else circles.random(random).filter { it in styles }).shuffled(random)
            if (pool.size < count) return@repeat
            val picked = pool.take(count)
            if (picked.toSet() == now.mix.map { it.style }.toSet()) return@repeat
            val weights = when (count) {
                1 -> listOf(100)
                2 -> listOf(50, 60, 65, 70, 75).random(random).let { listOf(it, 100 - it) }
                else -> listOf(listOf(50, 30, 20), listOf(40, 35, 25), listOf(60, 25, 15)).random(random)
            }
            val mood = if (random.nextInt(3) == 0) random.nextInt(8) else Tuning.AUTO
            return Tuning.of(*picked.zip(weights).toTypedArray()).copy(mood = mood, morph = now.morph, band = now.band)
        }
        return Tuning.of(styles.random(random) to 100).copy(morph = now.morph, band = now.band)
    }
}
