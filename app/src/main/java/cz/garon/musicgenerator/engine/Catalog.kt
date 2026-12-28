package cz.garon.musicgenerator.engine

import android.content.Context
import androidx.annotation.StringRes
import androidx.compose.ui.graphics.Color
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.model.Tuning

enum class Family(@param:StringRes val title: Int) {
    Electronic(R.string.family_electronic),
    Groove(R.string.family_groove),
    Jazz(R.string.family_jazz),
    Rock(R.string.family_rock),
    Pop(R.string.family_pop),
    World(R.string.family_world),
    Orchestral(R.string.family_orchestral),
}

class Style(val id: String, val index: Int, val family: Family, @param:StringRes val title: Int, val color: Color)

/** The styles and instruments of the engine with names and colours for people. */
class Catalog(val styles: List<Style>, private val instruments: List<Int>) {
    private val byId = styles.associateBy { it.id }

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
                val (id, family) = line.split('\t')
                val look = LOOKS[id] ?: error("style $id has no name")
                Style(id, i, Family.entries.first { it.name.equals(family, ignoreCase = true) }, look.first, Color(look.second))
            }
            return Catalog(styles, Native.patches().trim().lines().map { NAMES[it.substringBefore('\t')] ?: 0 })
        }

        private val LOOKS = mapOf(
            "house" to (R.string.style_house to 0xFFFF9F45),
            "deephouse" to (R.string.style_deephouse to 0xFF4C8DFF),
            "techno" to (R.string.style_techno to 0xFF8B6CFF),
            "trance" to (R.string.style_trance to 0xFF35D4FF),
            "dnb" to (R.string.style_dnb to 0xFFFF4770),
            "dubstep" to (R.string.style_dubstep to 0xFF9DF04A),
            "futurebass" to (R.string.style_futurebass to 0xFFFF85E1),
            "synthwave" to (R.string.style_synthwave to 0xFFFF3FA8),
            "ambient" to (R.string.style_ambient to 0xFF72E0D0),
            "downtempo" to (R.string.style_downtempo to 0xFF86A8CC),
            "lofi" to (R.string.style_lofi to 0xFFDDAE80),
            "electro" to (R.string.style_electro to 0xFF1FE3AA),
            "garage" to (R.string.style_garage to 0xFFC8F056),
            "chiptune" to (R.string.style_chiptune to 0xFF6BF58A),
            "industrial" to (R.string.style_industrial to 0xFFFF7953),
            "disco" to (R.string.style_disco to 0xFFFFC93C),
            "funk" to (R.string.style_funk to 0xFFFF7A3D),
            "soul" to (R.string.style_soul to 0xFFF0646C),
            "neosoul" to (R.string.style_neosoul to 0xFFC58BFF),
            "hiphop" to (R.string.style_hiphop to 0xFFF0B63C),
            "trap" to (R.string.style_trap to 0xFFE5614F),
            "reggae" to (R.string.style_reggae to 0xFF5CCB6A),
            "dub" to (R.string.style_dub to 0xFF3DB495),
            "afrobeat" to (R.string.style_afrobeat to 0xFFFFA62B),
            "swing" to (R.string.style_swing to 0xFFEBC06B),
            "jazzballad" to (R.string.style_jazzballad to 0xFF7F9BE0),
            "bossa" to (R.string.style_bossa to 0xFF66D19E),
            "blues" to (R.string.style_blues to 0xFF4F93FF),
            "fusion" to (R.string.style_fusion to 0xFFFF6C9A),
            "rock" to (R.string.style_rock to 0xFFFF5A4D),
            "indie" to (R.string.style_indie to 0xFF93D1DA),
            "metal" to (R.string.style_metal to 0xFFBCC5D1),
            "punk" to (R.string.style_punk to 0xFFFF4778),
            "postrock" to (R.string.style_postrock to 0xFF98A4F2),
            "country" to (R.string.style_country to 0xFFE2AB64),
            "folk" to (R.string.style_folk to 0xFFAFC272),
            "salsa" to (R.string.style_salsa to 0xFFFF7B66),
            "samba" to (R.string.style_samba to 0xFF36D57B),
            "reggaeton" to (R.string.style_reggaeton to 0xFFFF9F7C),
            "tango" to (R.string.style_tango to 0xFFE8475B),
            "cumbia" to (R.string.style_cumbia to 0xFFFFBC3D),
            "celtic" to (R.string.style_celtic to 0xFF4BDF9F),
            "polka" to (R.string.style_polka to 0xFFF4D768),
            "film" to (R.string.style_film to 0xFF7590F0),
            "classical" to (R.string.style_classical to 0xFFEBDCAE),
            "baroque" to (R.string.style_baroque to 0xFFDDB84A),
            "minimal" to (R.string.style_minimal to 0xFFA2D8DB),
            "piano" to (R.string.style_piano to 0xFFE9E7F2),
            "pop" to (R.string.style_pop to 0xFFFF79BB),
            "synthpop" to (R.string.style_synthpop to 0xFF5AD2FF),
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
            put(R.string.inst_synthbass, "bass_moog", "bass_sub", "bass_saw", "bass_acid", "bass_reese", "bass_wobble",
                "bass_fm", "bass_pluck", "bass_chip", "bass_neuro", "bass_squelch", "bass_roll")
            put(R.string.inst_808, "bass_808")
            put(R.string.inst_eguitar, "gtr_clean", "gtr_funk", "gtr_jazz", "gtr_valve", "gtr_echo", "gtr_twang")
            put(R.string.inst_distguitar, "gtr_crunch", "gtr_dist", "gtr_lead", "gtr_heavy")
            put(R.string.inst_acguitar, "gtr_steel", "gtr_nylon")
            put(R.string.inst_banjo, "banjo")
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
            put(R.string.inst_voices, "choir", "voice_ooh")
            put(R.string.inst_talkbox, "talkbox")
            put(R.string.inst_timpani, "timpani")
        }
    }
}
