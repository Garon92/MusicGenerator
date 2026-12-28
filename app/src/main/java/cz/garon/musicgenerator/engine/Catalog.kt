package cz.garon.musicgenerator.engine

import android.content.Context
import androidx.annotation.StringRes
import androidx.compose.ui.graphics.Color
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.model.Tuning

enum class Family(@param:StringRes val title: Int) {
    Pop(R.string.family_pop),
    Electronic(R.string.family_electronic),
    Hiphop(R.string.family_hiphop),
    Groove(R.string.family_groove),
    Rock(R.string.family_rock),
    Jazz(R.string.family_jazz),
    Folk(R.string.family_folk),
    Orchestral(R.string.family_orchestral),
    Latin(R.string.family_latin),
    Africa(R.string.family_africa),
    World(R.string.family_world),
}

class Style(val id: String, val index: Int, val family: Family, @param:StringRes val title: Int, val color: Color)

/** The styles and instruments of the engine with names and colours for people. */
class Catalog(val styles: List<Style>, private val instruments: List<Int>) {
    private val byId = styles.associateBy { it.id }

    val featured = listOf(
        "pop", "rock", "modernhiphop", "rap", "edm", "rb", "kpop", "house",
        "reggaeton", "dancepop", "traplatino", "poprap", "trap",
    ).map(byId::getValue)

    val more = styles.filterNot { it in featured }.groupBy { it.family }

    fun style(id: String) = byId[id]
    fun index(id: String) = byId[id]?.index ?: -1
    fun color(id: String) = byId[id]?.color ?: Color.White
    fun indices(t: Tuning) = IntArray(t.mix.size) { index(t.mix[it].style).coerceAtLeast(0) }

    /** Name of the instrument that plays a part; 0 = nothing worth a name. */
    @StringRes
    fun instrument(patch: Int): Int = instruments.getOrElse(patch) { 0 }

    companion object {
        fun load(context: Context): Catalog {
            check(context.packageName.isNotEmpty())
            val styles = Native.styles().trim().lines().mapIndexed { i, line ->
                val id = line.substringBefore('\t')
                val look = LOOKS[id] ?: error("style $id has no name")
                Style(id, i, look.family, look.title, Color(look.color))
            }
            return Catalog(styles, Native.patches().trim().lines().map { NAMES[it.substringBefore('\t')] ?: 0 })
        }

        // Browsing groups are more specific than the seven arranging families in the score.
        private class Look(val family: Family, @param:StringRes val title: Int, val color: Long)

        private val LOOKS = mapOf(
            "pop" to Look(Family.Pop, R.string.style_pop, 0xFFFF79BB),
            "synthpop" to Look(Family.Pop, R.string.style_synthpop, 0xFF5AD2FF),
            "popballad" to Look(Family.Pop, R.string.style_popballad, 0xFFEDE289),
            "dancepop" to Look(Family.Pop, R.string.style_dancepop, 0xFF9BE26C),
            "poprock" to Look(Family.Pop, R.string.style_poprock, 0xFF6EF598),
            "indiepop" to Look(Family.Pop, R.string.style_indiepop, 0xFF85EEF2),
            "hyperpop" to Look(Family.Pop, R.string.style_hyperpop, 0xFF6686E8),
            "electropop" to Look(Family.Pop, R.string.style_electropop, 0xFFAE7DE6),
            "acousticpop" to Look(Family.Pop, R.string.style_acousticpop, 0xFFF681E1),
            "bedroompop" to Look(Family.Pop, R.string.style_bedroompop, 0xFFEE606E),

            "house" to Look(Family.Electronic, R.string.style_house, 0xFFFF9F45),
            "deephouse" to Look(Family.Electronic, R.string.style_deephouse, 0xFF4C8DFF),
            "techno" to Look(Family.Electronic, R.string.style_techno, 0xFF8B6CFF),
            "trance" to Look(Family.Electronic, R.string.style_trance, 0xFF35D4FF),
            "dnb" to Look(Family.Electronic, R.string.style_dnb, 0xFFFF4770),
            "dubstep" to Look(Family.Electronic, R.string.style_dubstep, 0xFF9DF04A),
            "futurebass" to Look(Family.Electronic, R.string.style_futurebass, 0xFFFF85E1),
            "synthwave" to Look(Family.Electronic, R.string.style_synthwave, 0xFFFF3FA8),
            "ambient" to Look(Family.Electronic, R.string.style_ambient, 0xFF72E0D0),
            "downtempo" to Look(Family.Electronic, R.string.style_downtempo, 0xFF86A8CC),
            "lofi" to Look(Family.Electronic, R.string.style_lofi, 0xFFDDAE80),
            "electro" to Look(Family.Electronic, R.string.style_electro, 0xFF1FE3AA),
            "garage" to Look(Family.Electronic, R.string.style_garage, 0xFFC8F056),
            "chiptune" to Look(Family.Electronic, R.string.style_chiptune, 0xFF6BF58A),
            "industrial" to Look(Family.Electronic, R.string.style_industrial, 0xFFFF7953),
            "edm" to Look(Family.Electronic, R.string.style_edm, 0xFF6CE293),
            "techhouse" to Look(Family.Electronic, R.string.style_techhouse, 0xFF6EEEF5),
            "electrohouse" to Look(Family.Electronic, R.string.style_electrohouse, 0xFF859EF2),
            "progressivehouse" to Look(Family.Electronic, R.string.style_progressivehouse, 0xFFA566E8),
            "tropicalhouse" to Look(Family.Electronic, R.string.style_tropicalhouse, 0xFFE67DD1),
            "hardstyle" to Look(Family.Electronic, R.string.style_hardstyle, 0xFFF6818A),
            "psytrance" to Look(Family.Electronic, R.string.style_psytrance, 0xFFEEBA60),
            "bigroom" to Look(Family.Electronic, R.string.style_bigroom, 0xFFC2EB78),
            "triphop" to Look(Family.Electronic, R.string.style_triphop, 0xFF8EE994),
            "jungle" to Look(Family.Electronic, R.string.style_jungle, 0xFF5AF4D2),
            "vaporwave" to Look(Family.Electronic, R.string.style_vaporwave, 0xFF73B1F0),
            "liquidfunk" to Look(Family.Electronic, R.string.style_liquidfunk, 0xFF9F89ED),
            "phonk" to Look(Family.Electronic, R.string.style_phonk, 0xFFDA6CE2),
            "electroswing" to Look(Family.Electronic, R.string.style_electroswing, 0xFFF56E9D),
            "bigbeat" to Look(Family.Electronic, R.string.style_bigbeat, 0xFFF2AD85),

            "hiphop" to Look(Family.Hiphop, R.string.style_hiphop, 0xFFF0B63C),
            "trap" to Look(Family.Hiphop, R.string.style_trap, 0xFFE5614F),
            "modernhiphop" to Look(Family.Hiphop, R.string.style_modernhiphop, 0xFF89ED89),
            "rap" to Look(Family.Hiphop, R.string.style_rap, 0xFF6CE2C1),
            "drill" to Look(Family.Hiphop, R.string.style_drill, 0xFF6EBAF5),
            "grime" to Look(Family.Hiphop, R.string.style_grime, 0xFF9585F2),
            "poprap" to Look(Family.Hiphop, R.string.style_poprap, 0xFFD766E8),
            "jazzrap" to Look(Family.Hiphop, R.string.style_jazzrap, 0xFFE67DA8),
            "gangsterrap" to Look(Family.Hiphop, R.string.style_gangsterrap, 0xFFF6A481),
            "westcoastrap" to Look(Family.Hiphop, R.string.style_westcoastrap, 0xFFEBEE60),

            "disco" to Look(Family.Groove, R.string.style_disco, 0xFFFFC93C),
            "funk" to Look(Family.Groove, R.string.style_funk, 0xFFFF7A3D),
            "soul" to Look(Family.Groove, R.string.style_soul, 0xFFF0646C),
            "neosoul" to Look(Family.Groove, R.string.style_neosoul, 0xFFC58BFF),
            "rb" to Look(Family.Groove, R.string.style_rb, 0xFF6EF5F5),
            "gospel" to Look(Family.Groove, R.string.style_gospel, 0xFF85A4F2),
            "motown" to Look(Family.Groove, R.string.style_motown, 0xFF9E66E8),
            "newjackswing" to Look(Family.Groove, R.string.style_newjackswing, 0xFFE67DD6),
            "nudisco" to Look(Family.Groove, R.string.style_nudisco, 0xFFF68190),

            "rock" to Look(Family.Rock, R.string.style_rock, 0xFFFF5A4D),
            "indie" to Look(Family.Rock, R.string.style_indie, 0xFF93D1DA),
            "metal" to Look(Family.Rock, R.string.style_metal, 0xFFBCC5D1),
            "punk" to Look(Family.Rock, R.string.style_punk, 0xFFFF4778),
            "postrock" to Look(Family.Rock, R.string.style_postrock, 0xFF98A4F2),
            "hardrock" to Look(Family.Rock, R.string.style_hardrock, 0xFF85AFF2),
            "alternativerock" to Look(Family.Rock, R.string.style_alternativerock, 0xFF9166E8),
            "grunge" to Look(Family.Rock, R.string.style_grunge, 0xFFE67DE0),
            "poppunk" to Look(Family.Rock, R.string.style_poppunk, 0xFFF6819C),
            "progressiverock" to Look(Family.Rock, R.string.style_progressiverock, 0xFFEEA560),
            "psychedelicrock" to Look(Family.Rock, R.string.style_psychedelicrock, 0xFFD4EB78),
            "newwave" to Look(Family.Rock, R.string.style_newwave, 0xFF95E98E),
            "alternativemetal" to Look(Family.Rock, R.string.style_alternativemetal, 0xFF5AF4BB),
            "metalcore" to Look(Family.Rock, R.string.style_metalcore, 0xFF73C4F0),
            "numetal" to Look(Family.Rock, R.string.style_numetal, 0xFF9089ED),
            "deathmetal" to Look(Family.Rock, R.string.style_deathmetal, 0xFFC96CE2),
            "blackmetal" to Look(Family.Rock, R.string.style_blackmetal, 0xFFF56EB1),
            "symphonicmetal" to Look(Family.Rock, R.string.style_symphonicmetal, 0xFFF29D85),

            "swing" to Look(Family.Jazz, R.string.style_swing, 0xFFEBC06B),
            "jazzballad" to Look(Family.Jazz, R.string.style_jazzballad, 0xFF7F9BE0),
            "bossa" to Look(Family.Jazz, R.string.style_bossa, 0xFF66D19E),
            "blues" to Look(Family.Jazz, R.string.style_blues, 0xFF4F93FF),
            "fusion" to Look(Family.Jazz, R.string.style_fusion, 0xFFFF6C9A),
            "jazz" to Look(Family.Jazz, R.string.style_jazz, 0xFFF2AF85),
            "smoothjazz" to Look(Family.Jazz, R.string.style_smoothjazz, 0xFFDBE866),
            "latinjazz" to Look(Family.Jazz, R.string.style_latinjazz, 0xFF90E67D),
            "bebop" to Look(Family.Jazz, R.string.style_bebop, 0xFF81F6BF),
            "ragtime" to Look(Family.Jazz, R.string.style_ragtime, 0xFF60CAEE),
            "acidjazz" to Look(Family.Jazz, R.string.style_acidjazz, 0xFF787CEB),
            "bigband" to Look(Family.Jazz, R.string.style_bigband, 0xFFCC8EE9),
            "dixieland" to Look(Family.Jazz, R.string.style_dixieland, 0xFFF45AB6),

            "country" to Look(Family.Folk, R.string.style_country, 0xFFE2AB64),
            "folk" to Look(Family.Folk, R.string.style_folk, 0xFFAFC272),
            "celtic" to Look(Family.Folk, R.string.style_celtic, 0xFF4BDF9F),
            "polka" to Look(Family.Folk, R.string.style_polka, 0xFFF4D768),
            "bluegrass" to Look(Family.Folk, R.string.style_bluegrass, 0xFF826EF5),
            "folkrock" to Look(Family.Folk, R.string.style_folkrock, 0xFFE385F2),
            "indiefolk" to Look(Family.Folk, R.string.style_indiefolk, 0xFFE8669C),
            "countrypop" to Look(Family.Folk, R.string.style_countrypop, 0xFFE69C7D),
            "singersongwriter" to Look(Family.Folk, R.string.style_singersongwriter, 0xFFF4F681),
            "irishfolk" to Look(Family.Folk, R.string.style_irishfolk, 0xFF86EE60),

            "film" to Look(Family.Orchestral, R.string.style_film, 0xFF7590F0),
            "classical" to Look(Family.Orchestral, R.string.style_classical, 0xFFEBDCAE),
            "baroque" to Look(Family.Orchestral, R.string.style_baroque, 0xFFDDB84A),
            "minimal" to Look(Family.Orchestral, R.string.style_minimal, 0xFFA2D8DB),
            "piano" to Look(Family.Orchestral, R.string.style_piano, 0xFFE9E7F2),
            "opera" to Look(Family.Orchestral, R.string.style_opera, 0xFF85F285),
            "orchestra" to Look(Family.Orchestral, R.string.style_orchestra, 0xFF66E8C3),
            "videogamemusic" to Look(Family.Orchestral, R.string.style_videogamemusic, 0xFF7DB8E6),
            "newage" to Look(Family.Orchestral, R.string.style_newage, 0xFF9281F6),
            "classicalguitar" to Look(Family.Orchestral, R.string.style_classicalguitar, 0xFFDB60EE),

            "salsa" to Look(Family.Latin, R.string.style_salsa, 0xFFFF7B66),
            "samba" to Look(Family.Latin, R.string.style_samba, 0xFF36D57B),
            "reggaeton" to Look(Family.Latin, R.string.style_reggaeton, 0xFFFF9F7C),
            "tango" to Look(Family.Latin, R.string.style_tango, 0xFFE8475B),
            "cumbia" to Look(Family.Latin, R.string.style_cumbia, 0xFFFFBC3D),
            "latinpop" to Look(Family.Latin, R.string.style_latinpop, 0xFF8599F2),
            "latinrock" to Look(Family.Latin, R.string.style_latinrock, 0xFFAB66E8),
            "funkcarioca" to Look(Family.Latin, R.string.style_funkcarioca, 0xFFE67DCB),
            "traplatino" to Look(Family.Latin, R.string.style_traplatino, 0xFFF68185),
            "bachata" to Look(Family.Latin, R.string.style_bachata, 0xFFEEC160),
            "merengue" to Look(Family.Latin, R.string.style_merengue, 0xFFBDEB78),
            "corrido" to Look(Family.Latin, R.string.style_corrido, 0xFF8EE998),
            "norteno" to Look(Family.Latin, R.string.style_norteno, 0xFF5AF4DA),
            "banda" to Look(Family.Latin, R.string.style_banda, 0xFF73ABF0),
            "ranchera" to Look(Family.Latin, R.string.style_ranchera, 0xFFA489ED),
            "mariachi" to Look(Family.Latin, R.string.style_mariachi, 0xFFE06CE2),
            "sertanejo" to Look(Family.Latin, R.string.style_sertanejo, 0xFFF56E96),
            "pagode" to Look(Family.Latin, R.string.style_pagode, 0xFFF2B285),

            "reggae" to Look(Family.Africa, R.string.style_reggae, 0xFF5CCB6A),
            "dub" to Look(Family.Africa, R.string.style_dub, 0xFF3DB495),
            "afrobeat" to Look(Family.Africa, R.string.style_afrobeat, 0xFFFFA62B),
            "afrobeats" to Look(Family.Africa, R.string.style_afrobeats, 0xFFAF6CE2),
            "amapiano" to Look(Family.Africa, R.string.style_amapiano, 0xFFF56ECF),
            "afrohouse" to Look(Family.Africa, R.string.style_afrohouse, 0xFFF28585),
            "dancehall" to Look(Family.Africa, R.string.style_dancehall, 0xFFE8C366),
            "ska" to Look(Family.Africa, R.string.style_ska, 0xFFB8E67D),
            "soca" to Look(Family.Africa, R.string.style_soca, 0xFF81F692),
            "highlife" to Look(Family.Africa, R.string.style_highlife, 0xFF60EEDB),
            "kizomba" to Look(Family.Africa, R.string.style_kizomba, 0xFF78A8EB),

            "kpop" to Look(Family.World, R.string.style_kpop, 0xFF5AC3F4),
            "jpop" to Look(Family.World, R.string.style_jpop, 0xFF7773F0),
            "mandopop" to Look(Family.World, R.string.style_mandopop, 0xFFD489ED),
            "citypop" to Look(Family.World, R.string.style_citypop, 0xFFE26CAB),
            "filmi" to Look(Family.World, R.string.style_filmi, 0xFFF5866E),
            "hindustaniclassical" to Look(Family.World, R.string.style_hindustaniclassical, 0xFFF2E785),
            "arabpop" to Look(Family.World, R.string.style_arabpop, 0xFF98E866),
            "turkishpop" to Look(Family.World, R.string.style_turkishpop, 0xFF7DE6A0),
            "dangdut" to Look(Family.World, R.string.style_dangdut, 0xFF81F0F6),
            "flamenco" to Look(Family.World, R.string.style_flamenco, 0xFF6081EE),
            "fado" to Look(Family.World, R.string.style_fado, 0xFFAF78EB),
        )

        private val NAMES: Map<String, Int> = buildMap {
            fun put(name: Int, vararg ids: String) = ids.forEach { put(it, name) }
            put(R.string.inst_piano, "piano", "piano_soft", "piano_bright")
            put(R.string.inst_epiano, "rhodes", "rhodes_dark", "wurli", "fm_piano")
            put(R.string.inst_clav, "clav")
            put(R.string.inst_harpsi, "harpsi")
            put(R.string.inst_organ, "organ", "organ_soft", "organ_stab")
            put(R.string.inst_pipeorgan, "pipeorgan")
            put(R.string.inst_accordion, "accordion")
            put(R.string.inst_upright, "bass_upright", "contrabass", "cellos_bass")
            put(R.string.inst_ebass, "bass_finger", "bass_pick", "bass_flat")
            put(R.string.inst_synthbass, "bass_moog", "bass_sub", "bass_saw", "bass_acid", "bass_reese", "bass_roller", "bass_skip", "bass_wobble",
                "bass_fm", "bass_pluck", "bass_chip", "bass_neuro", "bass_squelch", "bass_roll", "bass_ebm")
            put(R.string.inst_808, "bass_808")
            put(R.string.inst_eguitar, "gtr_clean", "gtr_funk", "gtr_jazz", "gtr_valve", "gtr_echo", "gtr_twang")
            put(R.string.inst_distguitar, "gtr_crunch", "gtr_dist", "gtr_lead", "gtr_heavy")
            put(R.string.inst_acguitar, "gtr_steel", "gtr_nylon")
            put(R.string.inst_banjo, "banjo")
            put(R.string.inst_sitar, "sitar")
            put(R.string.inst_tanpura, "tanpura")
            put(R.string.inst_oud, "oud")
            put(R.string.inst_guitarra_pt, "guitarra_pt")
            put(R.string.inst_cavaquinho, "cavaquinho")
            put(R.string.inst_harp, "harp")
            put(R.string.inst_kalimba, "kalimba")
            put(R.string.inst_vibes, "vibes")
            put(R.string.inst_marimba, "marimba")
            put(R.string.inst_glock, "glock")
            put(R.string.inst_tubular, "tubular")
            put(R.string.inst_steelpan, "steelpan")
            put(R.string.inst_strings, "strings", "strings_low", "strings_spic", "strings_pizz")
            put(R.string.inst_violin, "violin")
            put(R.string.inst_cello, "cello")
            put(R.string.inst_trumpet, "trumpet", "trumpet_mute")
            put(R.string.inst_brass, "brass", "brass_stab")
            put(R.string.inst_horns, "horns")
            put(R.string.inst_sax, "sax_tenor", "sax_alto")
            put(R.string.inst_flute, "flute")
            put(R.string.inst_clarinet, "clarinet")
            put(R.string.inst_oboe, "oboe")
            put(R.string.inst_bassoon, "bassoon")
            put(R.string.inst_harmonica, "harmonica")
            put(R.string.inst_synth, "synth_stab", "supersaw", "saw_pluck", "pluck_soft", "arp_saw", "arp_square", "chip_arp", "strings_synth", "brass_synth", "lead_saw", "lead_super", "lead_square", "lead_soft", "lead_whistle", "lead_chip", "lead_fm")
            put(R.string.inst_pad, "pad_warm", "pad_saw", "pad_glass", "pad_dark")
            put(R.string.inst_bell, "fm_bell")
            put(R.string.inst_voices, "choir", "voice_ooh", "vocal_cut")
            put(R.string.inst_talkbox, "talkbox")
            put(R.string.inst_timpani, "timpani")
        }
    }
}
