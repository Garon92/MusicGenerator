package cz.garon.musicgenerator.model

import androidx.annotation.StringRes
import cz.garon.musicgenerator.R

/** Mixtures to start with. */
class ReadyMade(@param:StringRes val title: Int, val tuning: Tuning)

val READY_MADE = listOf(
    ReadyMade(R.string.preset_night, Tuning.of("synthwave" to 65, "techno" to 20, "ambient" to 15).copy(mood = 4)),
    ReadyMade(R.string.preset_cafe, Tuning.of("bossa" to 50, "jazzballad" to 30, "lofi" to 20).copy(mood = 1)),
    ReadyMade(R.string.preset_focus, Tuning.of("lofi" to 45, "ambient" to 30, "minimal" to 25).copy(dials = mapOf(Dial.Melody to 0.35f, Dial.Surprise to 0.1f))),
    ReadyMade(R.string.preset_electroswing, Tuning.of("swing" to 55, "house" to 45).copy(mood = 0)),
    ReadyMade(R.string.preset_run, Tuning.of("house" to 50, "disco" to 30, "trance" to 20).copy(dials = mapOf(Dial.Energy to 0.9f))),
    ReadyMade(R.string.preset_epic, Tuning.of("film" to 65, "postrock" to 35).copy(mood = 5)),
    ReadyMade(R.string.preset_rainy, Tuning.of("piano" to 45, "downtempo" to 35, "jazzballad" to 20).copy(mood = 2)),
    ReadyMade(R.string.preset_baroque, Tuning.of("techno" to 60, "baroque" to 40)),
    ReadyMade(R.string.preset_camp, Tuning.of("folk" to 60, "country" to 40).copy(mood = 1)),
    ReadyMade(R.string.preset_beach, Tuning.of("reggae" to 45, "bossa" to 30, "deephouse" to 25).copy(mood = 0)),
    ReadyMade(R.string.preset_space, Tuning.of("ambient" to 70, "synthwave" to 30).copy(mood = 4, dials = mapOf(Dial.Reverb to 0.9f))),
    ReadyMade(R.string.preset_sleep, Tuning.of("ambient" to 60, "piano" to 40).copy(mood = 6, dials = mapOf(Dial.Energy to 0.08f, Dial.Surprise to 0f))),
    ReadyMade(R.string.preset_kitchen, Tuning.of("funk" to 40, "soul" to 35, "disco" to 25).copy(mood = 0)),
    ReadyMade(R.string.preset_latin, Tuning.of("salsa" to 45, "cumbia" to 30, "reggaeton" to 25)),
    ReadyMade(R.string.preset_arcade, Tuning.of("chiptune" to 65, "dnb" to 35)),
    ReadyMade(R.string.preset_dungeon, Tuning.of("dubstep" to 55, "film" to 45).copy(mood = 3)),
    ReadyMade(R.string.preset_noir, Tuning.of("jazzballad" to 55, "downtempo" to 45).copy(mood = 3)),
    ReadyMade(R.string.preset_stadium, Tuning.of("rock" to 60, "pop" to 40).copy(mood = 5)),
    ReadyMade(R.string.preset_pub, Tuning.of("polka" to 60, "country" to 40).copy(mood = 0)),
    ReadyMade(R.string.preset_sunday, Tuning.of("neosoul" to 45, "lofi" to 30, "folk" to 25).copy(mood = 6)),
)
