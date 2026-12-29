package cz.garon.musicgenerator.model

import kotlin.random.Random

/** Mixtures out of the blue: mostly good neighbours, now and then a bold pair. The web player reads the same circles. */
object Inspiration {
    // Styles that like each other.
    internal val circles = listOf(
        listOf("house", "deephouse", "disco", "funk", "garage", "soul"),
        listOf("techno", "trance", "electro", "minimal", "ambient", "dub"),
        listOf("industrial", "techno", "electro", "metal", "dubstep"),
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
        listOf("edm", "bigroom", "progressivehouse", "electrohouse", "dancepop", "tropicalhouse", "kpop"),
        listOf("hardstyle", "psytrance", "trance", "techno", "bigbeat", "industrial"),
        listOf("techhouse", "afrohouse", "amapiano", "deephouse", "afrobeats", "kizomba"),
        listOf("afrobeats", "dancehall", "soca", "highlife", "reggaeton", "amapiano"),
        listOf("jungle", "liquidfunk", "dnb", "dub", "grime", "triphop"),
        listOf("vaporwave", "synthwave", "citypop", "phonk", "newwave", "electropop"),
        listOf("electroswing", "swing", "bigband", "dixieland", "house", "bigbeat"),
        listOf("electropop", "hyperpop", "indiepop", "bedroompop", "synthpop", "jpop", "dancepop"),
        listOf("popballad", "acousticpop", "singersongwriter", "countrypop", "gospel", "piano"),
        listOf("rap", "poprap", "gangsterrap", "westcoastrap", "funk", "grime", "drill"),
        listOf("modernhiphop", "trap", "drill", "phonk", "traplatino", "rap"),
        listOf("jazzrap", "triphop", "acidjazz", "lofi", "hiphop", "neosoul"),
        listOf("motown", "gospel", "soul", "rb", "newjackswing", "nudisco", "disco"),
        listOf("jazz", "bebop", "bigband", "ragtime", "latinjazz", "swing"),
        listOf("smoothjazz", "acidjazz", "citypop", "neosoul", "nudisco", "rb"),
        listOf("country", "bluegrass", "folkrock", "countrypop", "irishfolk", "celtic"),
        listOf("indiefolk", "singersongwriter", "acousticpop", "folkrock", "newage"),
        listOf("progressiverock", "psychedelicrock", "symphonicmetal", "orchestra", "opera"),
        listOf("alternativemetal", "numetal", "metalcore", "deathmetal", "blackmetal", "industrial"),
        listOf("hardrock", "grunge", "alternativerock", "progressiverock", "blues", "rock"),
        listOf("poppunk", "poprock", "ska", "alternativerock", "newwave", "punk"),
        listOf("mariachi", "ranchera", "corrido", "norteno", "banda", "latinrock"),
        listOf("bachata", "merengue", "salsa", "latinpop", "kizomba", "reggaeton"),
        listOf("pagode", "sertanejo", "samba", "funkcarioca", "bossa"),
        listOf("filmi", "arabpop", "turkishpop", "dangdut", "hindustaniclassical", "deephouse"),
        listOf("mandopop", "jpop", "kpop", "citypop", "videogamemusic", "chiptune"),
        listOf("classicalguitar", "flamenco", "fado", "tango", "bossa"),
        listOf("orchestra", "newage", "videogamemusic", "film", "opera"),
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
            return Tuning.of(*picked.zip(weights).toTypedArray())
        }
        return Tuning.of(styles.random(random) to 100)
    }
}
