package cz.garon.musicgenerator.ui

import android.content.Context
import android.content.res.Resources
import androidx.annotation.StringRes
import androidx.media3.common.MediaMetadata
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Native
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.model.ListeningMix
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

    private val minor = setOf(1, 2, 5, 6, 7, 10, 11)

    fun key(r: Resources, key: Int, mode: Int): String =
        if (mode in minor) r.getString(R.string.key_minor, r.getStringArray(R.array.keys_minor)[key.mod(12)])
        else r.getString(R.string.key_major, r.getStringArray(R.array.keys_major)[key.mod(12)])

    /** The instruments that carry the music right now, the most important first. */
    fun instruments(r: Resources, c: Catalog, now: Now, mix: ListeningMix, most: Int = 3): String {
        val parts = intArrayOf(Now.LEAD, Now.COMP, Now.BASS, Now.PAD, Now.ARP, Now.COMP2, Now.STAB, Now.COUNTER)
        return parts.filter(mix::heard).map { c.instrument(now.patch(it)) }.filter { it != 0 }.distinct().take(most).joinToString(", ") { r.getString(it) }
    }

    fun metadata(context: Context, playback: Playback, piece: Piece?): MediaMetadata {
        val r = context.resources
        val t = if (piece == null) playback.library.tuning.value else playback.audible.value
        return MediaMetadata.Builder()
            .setTitle(piece?.let { title(r, it) } ?: r.getString(R.string.app_name))
            .setArtist(mix(r, playback.catalog, t))
            .setAlbumTitle(r.getString(R.string.app_name))
            .setMediaType(MediaMetadata.MEDIA_TYPE_MUSIC)
            .setIsPlayable(true)
            .setIsBrowsable(false)
            .setArtworkData(Cover.png(playback.catalog, t, piece?.seed ?: 0), MediaMetadata.PICTURE_TYPE_FRONT_COVER)
            .build()
    }

    fun duration(ms: Long): String {
        val s = (ms / 1000).coerceAtLeast(0)
        return if (s >= 3600) "%d:%02d:%02d".format(s / 3600, s / 60 % 60, s % 60) else "%d:%02d".format(s / 60, s % 60)
    }
}
