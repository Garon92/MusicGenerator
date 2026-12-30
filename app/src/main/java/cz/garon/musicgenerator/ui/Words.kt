package cz.garon.musicgenerator.ui

import android.content.Context
import android.content.res.Resources
import androidx.annotation.StringRes
import androidx.media3.common.MediaMetadata
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Cast
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Native
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning

/** Turns what the engine knows into words. */
object Words {
    fun title(r: Resources, p: Piece): String = Native.title(p.seed, p.valence, p.energy, r.getBoolean(R.bool.english_titles))

    /** "Techno 70 % · Jazz 30 %" */
    fun mix(r: Resources, c: Catalog, t: Tuning, percents: Boolean = true): String {
        val shares = t.percents()
        return t.mix.mapIndexed { i, s ->
            val name = c.style(s.style)?.let { r.getString(it.title) } ?: s.style
            if (percents && t.mix.size > 1) "$name ${shares[i]} %" else name
        }.joinToString(if (percents) " · " else " + ")
    }

    /** The same for a narrow column: no line begins with a dot, a number or a %, and no name is torn in two. */
    fun tiedMix(r: Resources, c: Catalog, t: Tuning): String = mix(r, c, t).tied().replace("\u00A0·\u00A0", "\u00A0· ")

    private fun String.tied() = replace(' ', '\u00A0')

    /** "Reggae + Bossa nova", or the shares in a piece from before the genres had one band. */
    fun band(r: Resources, c: Catalog, cast: Cast?, t: Tuning): String =
        if (cast == null) tiedMix(r, c, t) else r.getString(R.string.band, r.getString(cast.leader.title).tied(), r.getString(cast.guest.title).tied())

    /** "Techno 70 % · Jazz 30 %", the biggest share first, tied like [tiedMix]. */
    fun shares(r: Resources, c: Catalog, t: Tuning): String {
        val percents = t.percents()
        return t.mix.indices.sortedByDescending { t.mix[it].weight }.joinToString("\u00A0· ") { "${c.style(t.mix[it].style)?.let { s -> r.getString(s.title).tied() }}\u00A0${percents[it]}\u00A0%" }
    }

    @StringRes
    fun section(letter: Char): Int = when (letter) {
        'i' -> R.string.section_i
        'a' -> R.string.section_a
        'p' -> R.string.section_p
        'b' -> R.string.section_b
        'c' -> R.string.section_c
        's' -> R.string.section_s
        'k' -> R.string.section_k
        'u' -> R.string.section_u
        'd' -> R.string.section_d
        'o' -> R.string.section_o
        else -> R.string.section_e
    }

    fun metadata(context: Context, playback: Playback, piece: Piece?): MediaMetadata {
        val r = context.resources
        val t = if (piece == null) playback.library.tuning.value else playback.audible.value
        val cast = if (piece == null) playback.cast.value else playback.castOf(piece)
        return MediaMetadata.Builder()
            .setTitle(if (t.empty) r.getString(R.string.silence) else piece?.let { title(r, it) } ?: r.getString(R.string.app_name))
            .setArtist(if (t.empty) r.getString(R.string.pick) else band(r, playback.catalog, cast, t))
            .setAlbumTitle(r.getString(R.string.app_name))
            .setMediaType(MediaMetadata.MEDIA_TYPE_MUSIC)
            .setIsPlayable(true)
            .setIsBrowsable(false)
            .setArtworkData(Cover.png(cast, playback.catalog, t, piece?.seed ?: 0), MediaMetadata.PICTURE_TYPE_FRONT_COVER)
            .build()
    }

    fun duration(ms: Long): String {
        val s = (ms / 1000).coerceAtLeast(0)
        return if (s >= 3600) "%d:%02d:%02d".format(s / 3600, s / 60 % 60, s % 60) else "%d:%02d".format(s / 60, s % 60)
    }
}
