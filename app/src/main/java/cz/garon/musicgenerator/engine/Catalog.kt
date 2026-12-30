package cz.garon.musicgenerator.engine

import android.content.Context
import androidx.annotation.StringRes
import androidx.compose.ui.graphics.Color
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.model.Tuning

/** In the order of the rainbow: each family has its own part of the colour circle. [short] = its name in the picker, [sign] = the genre whose picture stands for it. */
enum class Family(@param:StringRes val title: Int, @param:StringRes val short: Int, val sign: String) {
    Pop(R.string.family_pop, R.string.short_pop, "pop"),
    Rock(R.string.family_rock, R.string.short_rock, "rock"),
    Latin(R.string.family_latin, R.string.short_latin, "salsa"),
    Africa(R.string.family_africa, R.string.short_africa, "afrohouse"),
    Folk(R.string.family_folk, R.string.short_folk, "folk"),
    World(R.string.family_world, R.string.short_world, "mandopop"),
    Electronic(R.string.family_electronic, R.string.short_electronic, "techno"),
    Orchestral(R.string.family_orchestral, R.string.short_orchestral, "piano"),
    Jazz(R.string.family_jazz, R.string.short_jazz, "jazz"),
    Hiphop(R.string.family_hiphop, R.string.short_hiphop, "hiphop"),
    Groove(R.string.family_groove, R.string.short_groove, "disco"),
}

class Style(val id: String, val index: Int, val family: Family, @param:StringRes val title: Int, val color: Color)

/** The genres that play a piece together, the one that wrote it first. The notes carry their places in this list. */
data class Cast(val players: List<Style>) {
    /** From left to right, as in the mix. */
    fun inOrder(t: Tuning) = players.sortedBy { player -> t.mix.indexOfFirst { it.style == player.id } }
}

/** The styles of the engine with names and colours for people. */
class Catalog(val styles: List<Style>) {
    private val byId = styles.associateBy { it.id }

    /** The way the picker shows them: families and genres go through the rainbow. */
    val groups: Map<Family, List<Style>> = LOOKS.keys.map(byId::getValue).groupBy { it.family }

    val featured = listOf(
        "pop", "dancepop", "rock", "reggaeton", "traplatino", "kpop",
        "house", "edm", "modernhiphop", "rap", "trap", "rb",
    ).map(byId::getValue)

    fun style(id: String) = byId[id]
    fun index(id: String) = byId[id]?.index ?: -1
    fun color(id: String) = byId[id]?.color ?: Color.White
    fun indices(t: Tuning) = IntArray(t.mix.size) { index(t.mix[it].style).coerceAtLeast(0) }

    companion object {
        fun load(context: Context): Catalog {
            check(context.packageName.isNotEmpty())
            val styles = Native.styles().trim().lines().mapIndexed { i, line ->
                val id = line.substringBefore('\t')
                val look = LOOKS[id] ?: error("style $id has no name")
                Style(id, i, look.family, look.title, Color(look.color))
            }
            return Catalog(styles)
        }

        // Browsing groups are more specific than the seven arranging families in the score.
        // tools/signs/build.py paints the colours. The order here is the order in the picker.
        private class Look(val family: Family, @param:StringRes val title: Int, val color: Long)

        private val LOOKS = mapOf(
            "pop" to Look(Family.Pop, R.string.style_pop, 0xFFFD57C1),
            "dancepop" to Look(Family.Pop, R.string.style_dancepop, 0xFFFD7CC4),
            "electropop" to Look(Family.Pop, R.string.style_electropop, 0xFFFB40AD),
            "synthpop" to Look(Family.Pop, R.string.style_synthpop, 0xFFFD59AD),
            "hyperpop" to Look(Family.Pop, R.string.style_hyperpop, 0xFFFD7CB4),
            "indiepop" to Look(Family.Pop, R.string.style_indiepop, 0xFFFC4099),
            "bedroompop" to Look(Family.Pop, R.string.style_bedroompop, 0xFFFD5E9D),
            "popballad" to Look(Family.Pop, R.string.style_popballad, 0xFFFD7CA5),
            "acousticpop" to Look(Family.Pop, R.string.style_acousticpop, 0xFFFC4185),
            "poprock" to Look(Family.Pop, R.string.style_poprock, 0xFFFD5E8B),

            "rock" to Look(Family.Rock, R.string.style_rock, 0xFFFD617E),
            "hardrock" to Look(Family.Rock, R.string.style_hardrock, 0xFFFD808E),
            "alternativerock" to Look(Family.Rock, R.string.style_alternativerock, 0xFFFC4A66),
            "indie" to Look(Family.Rock, R.string.style_indie, 0xFFFD6471),
            "grunge" to Look(Family.Rock, R.string.style_grunge, 0xFFFD8284),
            "punk" to Look(Family.Rock, R.string.style_punk, 0xFFFC4D56),
            "poppunk" to Look(Family.Rock, R.string.style_poppunk, 0xFFFD6663),
            "newwave" to Look(Family.Rock, R.string.style_newwave, 0xFFFD8379),
            "postrock" to Look(Family.Rock, R.string.style_postrock, 0xFFFC5044),
            "progressiverock" to Look(Family.Rock, R.string.style_progressiverock, 0xFFFD6854),
            "psychedelicrock" to Look(Family.Rock, R.string.style_psychedelicrock, 0xFFFD856E),
            "metal" to Look(Family.Rock, R.string.style_metal, 0xFFFC5632),
            "alternativemetal" to Look(Family.Rock, R.string.style_alternativemetal, 0xFFFD704B),
            "numetal" to Look(Family.Rock, R.string.style_numetal, 0xFFFD8E6D),
            "metalcore" to Look(Family.Rock, R.string.style_metalcore, 0xFFFC6326),
            "deathmetal" to Look(Family.Rock, R.string.style_deathmetal, 0xFFFD7B46),
            "blackmetal" to Look(Family.Rock, R.string.style_blackmetal, 0xFFFD9568),
            "symphonicmetal" to Look(Family.Rock, R.string.style_symphonicmetal, 0xFFFB6E14),

            "salsa" to Look(Family.Latin, R.string.style_salsa, 0xFFFD8631),
            "bachata" to Look(Family.Latin, R.string.style_bachata, 0xFFFDA163),
            "merengue" to Look(Family.Latin, R.string.style_merengue, 0xFFF48215),
            "cumbia" to Look(Family.Latin, R.string.style_cumbia, 0xFFFD8D1F),
            "reggaeton" to Look(Family.Latin, R.string.style_reggaeton, 0xFFFDA75E),
            "traplatino" to Look(Family.Latin, R.string.style_traplatino, 0xFFF08B16),
            "latinpop" to Look(Family.Latin, R.string.style_latinpop, 0xFFFA9518),
            "latinrock" to Look(Family.Latin, R.string.style_latinrock, 0xFFFDAD58),
            "tango" to Look(Family.Latin, R.string.style_tango, 0xFFEC9417),
            "mariachi" to Look(Family.Latin, R.string.style_mariachi, 0xFFF69E19),
            "ranchera" to Look(Family.Latin, R.string.style_ranchera, 0xFFFDB350),
            "corrido" to Look(Family.Latin, R.string.style_corrido, 0xFFE89C17),
            "norteno" to Look(Family.Latin, R.string.style_norteno, 0xFFF2A619),
            "banda" to Look(Family.Latin, R.string.style_banda, 0xFFFDB944),
            "samba" to Look(Family.Latin, R.string.style_samba, 0xFFE5A318),
            "pagode" to Look(Family.Latin, R.string.style_pagode, 0xFFEEAE1A),
            "sertanejo" to Look(Family.Latin, R.string.style_sertanejo, 0xFFFDBF2F),
            "funkcarioca" to Look(Family.Latin, R.string.style_funkcarioca, 0xFFE1AB19),

            "afrobeat" to Look(Family.Africa, R.string.style_afrobeat, 0xFFE8BB1C),
            "afrobeats" to Look(Family.Africa, R.string.style_afrobeats, 0xFFF8CD1F),
            "highlife" to Look(Family.Africa, R.string.style_highlife, 0xFFDAB81A),
            "amapiano" to Look(Family.Africa, R.string.style_amapiano, 0xFFE3C51D),
            "afrohouse" to Look(Family.Africa, R.string.style_afrohouse, 0xFFF2D720),
            "kizomba" to Look(Family.Africa, R.string.style_kizomba, 0xFFD7C41C),
            "soca" to Look(Family.Africa, R.string.style_soca, 0xFFDFD11E),
            "dancehall" to Look(Family.Africa, R.string.style_dancehall, 0xFFECE321),
            "ska" to Look(Family.Africa, R.string.style_ska, 0xFFD1CF1D),
            "reggae" to Look(Family.Africa, R.string.style_reggae, 0xFFD7DB1F),
            "dub" to Look(Family.Africa, R.string.style_dub, 0xFFDFEB22),

            "folk" to Look(Family.Folk, R.string.style_folk, 0xFFBFDF1F),
            "folkrock" to Look(Family.Folk, R.string.style_folkrock, 0xFFC4EF21),
            "indiefolk" to Look(Family.Folk, R.string.style_indiefolk, 0xFFA6D51C),
            "singersongwriter" to Look(Family.Folk, R.string.style_singersongwriter, 0xFFA7E21E),
            "country" to Look(Family.Folk, R.string.style_country, 0xFFA8F221),
            "countrypop" to Look(Family.Folk, R.string.style_countrypop, 0xFF8AD81B),
            "bluegrass" to Look(Family.Folk, R.string.style_bluegrass, 0xFF84E31D),
            "polka" to Look(Family.Folk, R.string.style_polka, 0xFF83F536),
            "celtic" to Look(Family.Folk, R.string.style_celtic, 0xFF5DDC1B),
            "irishfolk" to Look(Family.Folk, R.string.style_irishfolk, 0xFF56E639),

            "flamenco" to Look(Family.World, R.string.style_flamenco, 0xFF21E95C),
            "fado" to Look(Family.World, R.string.style_fado, 0xFF24F975),
            "turkishpop" to Look(Family.World, R.string.style_turkishpop, 0xFF1FDC73),
            "arabpop" to Look(Family.World, R.string.style_arabpop, 0xFF21E683),
            "filmi" to Look(Family.World, R.string.style_filmi, 0xFF25F998),
            "hindustaniclassical" to Look(Family.World, R.string.style_hindustaniclassical, 0xFF1FDC8E),
            "dangdut" to Look(Family.World, R.string.style_dangdut, 0xFF21E69D),
            "mandopop" to Look(Family.World, R.string.style_mandopop, 0xFF25F7AF),
            "citypop" to Look(Family.World, R.string.style_citypop, 0xFF1FDAA1),
            "jpop" to Look(Family.World, R.string.style_jpop, 0xFF21E5AF),
            "kpop" to Look(Family.World, R.string.style_kpop, 0xFF25F7C3),

            "house" to Look(Family.Electronic, R.string.style_house, 0xFF22E5C1),
            "deephouse" to Look(Family.Electronic, R.string.style_deephouse, 0xFF25F5D3),
            "techhouse" to Look(Family.Electronic, R.string.style_techhouse, 0xFF20D9BE),
            "progressivehouse" to Look(Family.Electronic, R.string.style_progressivehouse, 0xFF22E4CB),
            "electrohouse" to Look(Family.Electronic, R.string.style_electrohouse, 0xFF25F4DD),
            "tropicalhouse" to Look(Family.Electronic, R.string.style_tropicalhouse, 0xFF20D8C7),
            "garage" to Look(Family.Electronic, R.string.style_garage, 0xFF22E4D5),
            "edm" to Look(Family.Electronic, R.string.style_edm, 0xFF25F5E8),
            "bigroom" to Look(Family.Electronic, R.string.style_bigroom, 0xFF20D9D0),
            "hardstyle" to Look(Family.Electronic, R.string.style_hardstyle, 0xFF22E3DD),
            "techno" to Look(Family.Electronic, R.string.style_techno, 0xFF25F3F0),
            "trance" to Look(Family.Electronic, R.string.style_trance, 0xFF20D8D8),
            "psytrance" to Look(Family.Electronic, R.string.style_psytrance, 0xFF22E0E4),
            "electro" to Look(Family.Electronic, R.string.style_electro, 0xFF24EEF5),
            "industrial" to Look(Family.Electronic, R.string.style_industrial, 0xFF1FD3DC),
            "bigbeat" to Look(Family.Electronic, R.string.style_bigbeat, 0xFF21DCE7),
            "electroswing" to Look(Family.Electronic, R.string.style_electroswing, 0xFF24EAF9),
            "dubstep" to Look(Family.Electronic, R.string.style_dubstep, 0xFF1ECEDF),
            "futurebass" to Look(Family.Electronic, R.string.style_futurebass, 0xFF20D7EB),
            "dnb" to Look(Family.Electronic, R.string.style_dnb, 0xFF23E5FD),
            "jungle" to Look(Family.Electronic, R.string.style_jungle, 0xFF1DC8E1),
            "liquidfunk" to Look(Family.Electronic, R.string.style_liquidfunk, 0xFF1FD2EF),
            "phonk" to Look(Family.Electronic, R.string.style_phonk, 0xFF42DEFD),
            "synthwave" to Look(Family.Electronic, R.string.style_synthwave, 0xFF1CC3E4),
            "vaporwave" to Look(Family.Electronic, R.string.style_vaporwave, 0xFF1ECDF3),
            "chiptune" to Look(Family.Electronic, R.string.style_chiptune, 0xFF52D8FD),
            "triphop" to Look(Family.Electronic, R.string.style_triphop, 0xFF1BBEE7),
            "downtempo" to Look(Family.Electronic, R.string.style_downtempo, 0xFF1DC8F7),
            "lofi" to Look(Family.Electronic, R.string.style_lofi, 0xFF5CD3FD),
            "ambient" to Look(Family.Electronic, R.string.style_ambient, 0xFF1ABAEB),

            "piano" to Look(Family.Orchestral, R.string.style_piano, 0xFF26BEFD),
            "classical" to Look(Family.Orchestral, R.string.style_classical, 0xFF68C8FD),
            "orchestra" to Look(Family.Orchestral, R.string.style_orchestra, 0xFF19AFF6),
            "baroque" to Look(Family.Orchestral, R.string.style_baroque, 0xFF3EB6FD),
            "opera" to Look(Family.Orchestral, R.string.style_opera, 0xFF6DC0FD),
            "classicalguitar" to Look(Family.Orchestral, R.string.style_classicalguitar, 0xFF17A5FC),
            "minimal" to Look(Family.Orchestral, R.string.style_minimal, 0xFF48ABFC),
            "newage" to Look(Family.Orchestral, R.string.style_newage, 0xFF6FB7FD),
            "film" to Look(Family.Orchestral, R.string.style_film, 0xFF339AFC),
            "videogamemusic" to Look(Family.Orchestral, R.string.style_videogamemusic, 0xFF52A1FC),

            "blues" to Look(Family.Jazz, R.string.style_blues, 0xFF649DFC),
            "jazz" to Look(Family.Jazz, R.string.style_jazz, 0xFF80ACFD),
            "swing" to Look(Family.Jazz, R.string.style_swing, 0xFF5F90FC),
            "bigband" to Look(Family.Jazz, R.string.style_bigband, 0xFF7399FC),
            "bebop" to Look(Family.Jazz, R.string.style_bebop, 0xFF8BA8FD),
            "dixieland" to Look(Family.Jazz, R.string.style_dixieland, 0xFF6F8BFC),
            "ragtime" to Look(Family.Jazz, R.string.style_ragtime, 0xFF7F96FC),
            "jazzballad" to Look(Family.Jazz, R.string.style_jazzballad, 0xFF95A5FD),
            "smoothjazz" to Look(Family.Jazz, R.string.style_smoothjazz, 0xFF7D87FC),
            "bossa" to Look(Family.Jazz, R.string.style_bossa, 0xFF8B91FC),
            "latinjazz" to Look(Family.Jazz, R.string.style_latinjazz, 0xFF9FA2FD),
            "fusion" to Look(Family.Jazz, R.string.style_fusion, 0xFF8A82FC),
            "acidjazz" to Look(Family.Jazz, R.string.style_acidjazz, 0xFF978DFC),

            "hiphop" to Look(Family.Hiphop, R.string.style_hiphop, 0xFFA288FC),
            "modernhiphop" to Look(Family.Hiphop, R.string.style_modernhiphop, 0xFFB299FD),
            "rap" to Look(Family.Hiphop, R.string.style_rap, 0xFFA375FC),
            "jazzrap" to Look(Family.Hiphop, R.string.style_jazzrap, 0xFFAF81FC),
            "poprap" to Look(Family.Hiphop, R.string.style_poprap, 0xFFBD93FD),
            "gangsterrap" to Look(Family.Hiphop, R.string.style_gangsterrap, 0xFFB16CFC),
            "westcoastrap" to Look(Family.Hiphop, R.string.style_westcoastrap, 0xFFBC78FC),
            "trap" to Look(Family.Hiphop, R.string.style_trap, 0xFFCA8CFD),
            "drill" to Look(Family.Hiphop, R.string.style_drill, 0xFFC15EFC),
            "grime" to Look(Family.Hiphop, R.string.style_grime, 0xFFCC6CFC),

            "funk" to Look(Family.Groove, R.string.style_funk, 0xFFDB5EFA),
            "disco" to Look(Family.Groove, R.string.style_disco, 0xFFEA7BFD),
            "nudisco" to Look(Family.Groove, R.string.style_nudisco, 0xFFDE55EB),
            "soul" to Look(Family.Groove, R.string.style_soul, 0xFFEF61F3),
            "motown" to Look(Family.Groove, R.string.style_motown, 0xFFFD7BF8),
            "gospel" to Look(Family.Groove, R.string.style_gospel, 0xFFEC53DE),
            "rb" to Look(Family.Groove, R.string.style_rb, 0xFFF95CE3),
            "neosoul" to Look(Family.Groove, R.string.style_neosoul, 0xFFFD7BE1),
            "newjackswing" to Look(Family.Groove, R.string.style_newjackswing, 0xFFF14ACA),
        )
    }
}
