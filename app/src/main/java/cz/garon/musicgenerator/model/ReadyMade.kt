package cz.garon.musicgenerator.model

import androidx.annotation.StringRes
import cz.garon.musicgenerator.R

/** A mix for a mood or an occasion. The web player shows the same ones (tools/web/catalog.py). */
class ReadyMade(@param:StringRes val title: Int, val tuning: Tuning)

val READY_MADE = listOf(
    ReadyMade(R.string.mood_cafe, Tuning.of("bossa" to 50, "jazzballad" to 30, "lofi" to 20)),
    ReadyMade(R.string.mood_focus, Tuning.of("lofi" to 45, "ambient" to 30, "minimal" to 25)),
    ReadyMade(R.string.mood_party, Tuning.of("dancepop" to 45, "house" to 35, "reggaeton" to 20)),
    ReadyMade(R.string.mood_night, Tuning.of("synthwave" to 65, "techno" to 20, "ambient" to 15)),
    ReadyMade(R.string.mood_kitchen, Tuning.of("funk" to 40, "soul" to 35, "disco" to 25)),
    ReadyMade(R.string.mood_workout, Tuning.of("edm" to 45, "trap" to 30, "hardstyle" to 25)),
    ReadyMade(R.string.mood_road, Tuning.of("poprock" to 50, "countrypop" to 30, "indie" to 20)),
    ReadyMade(R.string.mood_sunday, Tuning.of("neosoul" to 45, "lofi" to 30, "acousticpop" to 25)),
    ReadyMade(R.string.mood_beach, Tuning.of("reggae" to 45, "tropicalhouse" to 30, "bossa" to 25)),
    ReadyMade(R.string.mood_romance, Tuning.of("rb" to 45, "smoothjazz" to 30, "popballad" to 25)),
    ReadyMade(R.string.mood_rainy, Tuning.of("piano" to 45, "downtempo" to 35, "jazzballad" to 20)),
    ReadyMade(R.string.mood_latin, Tuning.of("salsa" to 45, "cumbia" to 30, "reggaeton" to 25)),
    ReadyMade(R.string.mood_camp, Tuning.of("folk" to 50, "country" to 30, "singersongwriter" to 20)),
    ReadyMade(R.string.mood_sleep, Tuning.of("ambient" to 60, "piano" to 40)),
    ReadyMade(R.string.mood_epic, Tuning.of("film" to 65, "postrock" to 35)),
    ReadyMade(R.string.mood_space, Tuning.of("ambient" to 70, "synthwave" to 30)),
    ReadyMade(R.string.mood_arcade, Tuning.of("chiptune" to 65, "dnb" to 35)),
    ReadyMade(R.string.mood_baroque, Tuning.of("techno" to 60, "baroque" to 40)),
)
