package cz.garon.musicgenerator.engine

import android.content.res.AssetManager
import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.MixPart
import java.nio.ByteBuffer

/** The composer and the instruments, written in C++ (folder engine). */
object Native {
    init {
        System.loadLibrary("musicgenerator")
    }

    /** [offline] = nobody is listening, so it may wait until every instrument is loaded. */
    external fun create(assets: AssetManager, sampleRate: Int, seed: Long, loaders: Int, megabytes: Int, offline: Boolean): Long
    external fun destroy(handle: Long)

    private external fun setLevels(handle: Long, drums: Int, bass: Int, backing: Int, lead: Int)
    fun mix(handle: Long, mix: ListeningMix) = setLevels(
        handle, mix.effective(MixPart.Drums), mix.effective(MixPart.Bass),
        mix.effective(MixPart.Backing), mix.effective(MixPart.Lead),
    )

    /** Whether anybody may rap and sing, heard from the next bar. */
    external fun sing(handle: Long, on: Boolean)

    /** True = a genre that was not there before, and with it a new piece. */
    external fun set(handle: Long, styles: IntArray, weights: FloatArray, params: FloatArray, revision: Int = 0): Boolean

    /** Shares under a finger: how loud the genres are against one another follows at once. What they play waits for [set]. */
    external fun lean(handle: Long, styles: IntArray, weights: FloatArray)

    /** The three genres that play the music that was asked for last, the one that wrote it first, -1 = nobody. */
    external fun coming(handle: Long): IntArray

    /** The same for the piece of this seed. */
    external fun cast(styles: IntArray, weights: FloatArray, seed: Long): IntArray
    external fun planRadio(handle: Long, styles: IntArray, weights: FloatArray, params: FloatArray, revision: Int, bars: Int)
    external fun cancelRadio(handle: Long): Boolean
    external fun radioLeft(handle: Long): Int
    external fun skip(handle: Long)
    external fun setAndSkip(handle: Long, styles: IntArray, weights: FloatArray, params: FloatArray, revision: Int)
    external fun reserveJump(handle: Long): Long
    external fun replay(handle: Long, seed: Long, key: Int, startMode: Int, startBpm: Double, rows: Array<FloatArray>, revision: Int, generation: Int, fromBar: Int, ticket: Long)
    external fun songMap(seed: Long, key: Int, startMode: Int, startBpm: Double, rows: Array<FloatArray>, generation: Int): DoubleArray
    external fun chordChart(seed: Long, key: Int, startMode: Int, startBpm: Double, rows: Array<FloatArray>, generation: Int): Array<String>
    external fun prepare(handle: Long)
    external fun prepared(handle: Long): Boolean
    external fun busy(handle: Long): Boolean

    /** The coming piece starts at once, without the rest of the old one. Only for the thread that renders. */
    external fun startOver(handle: Long)

    /** Stereo floats into a direct buffer. [slack] = seconds of sound still waiting to be played. */
    external fun render(handle: Long, buffer: ByteBuffer, frames: Int, slack: Float)
    external fun position(handle: Long): Long

    /** What is heard at a frame, see [Now]. */
    external fun now(handle: Long, frame: Long, out: FloatArray): Boolean

    /** The notes that began between two frames, five numbers each: seconds since then, kind, key, strength, which of the genres in [cast] plays it. */
    external fun struck(handle: Long, after: Long, until: Long, out: FloatArray): Int
    external fun seedAt(handle: Long, frame: Long): Long
    external fun startBpmAt(handle: Long, frame: Long): Double
    external fun timelineAt(handle: Long, frame: Long): Array<FloatArray>?
    external fun chordAt(handle: Long, frame: Long): String

    external fun title(seed: Long, valence: Float, energy: Float, english: Boolean): String
    external fun styles(): String
    external fun automatic(styles: IntArray, weights: FloatArray, params: FloatArray): FloatArray
}

/** A readable view of the numbers from [Native.now]. */
class Now(val v: FloatArray = FloatArray(SIZE)) {
    val low get() = v[PARTS]
    val mid get() = v[PARTS + 1]
    val phase get() = v[19]
    val bpm get() = v[20]
    val beats get() = v[21]
    val energy get() = v[22]
    val bar get() = v[23].toInt()
    val bars get() = v[24].toInt()
    val pieceBar get() = v[25].toInt()
    val pieceBars get() = v[26].toInt()
    val key get() = v[27].toInt()
    val home get() = v[28].toInt()
    val mode get() = v[29].toInt()
    val metre get() = v[30].toInt()
    val section get() = v[31].toInt().toChar()
    val morph get() = v[32]
    val piece get() = v[33].toInt()
    val barSeconds get() = v[34]
    val valence get() = v[66]
    val liveliness get() = v[67]
    val startMode get() = v[68].toInt()
    val startKey get() = v[69].toInt()
    val cue get() = v[70].toInt()
    val revision get() = v[71].toInt()
    val generation get() = v[72 + ROLES].toInt()

    /** The genres that play, the one that wrote the piece first, -1 = nobody. */
    val cast get() = IntArray(3) { v[73 + ROLES + it].toInt() }

    /** Somebody raps or sings in this piece, or would if the listener wanted it. */
    val voiced get() = v[76 + ROLES] > 0

    fun level(part: Int) = v[part]
    fun patch(part: Int) = v[35 + part].toInt()
    fun source(role: Int) = v[52 + role].toInt()
    fun assigned(role: Int) = v[72 + role].toInt()

    companion object {
        const val PARTS = 17
        const val ROLES = 14
        const val SIZE = 72 + ROLES + 5
        const val KICK = 0
        const val SNARE = 1
        const val HATS = 2
        const val CYMBALS = 3
        const val PERC = 4
        const val BASS = 5
        const val COMP = 6
        const val COMP2 = 7
        const val PAD = 8
        const val ARP = 9
        const val LEAD = 10
        const val COUNTER = 11
        const val STAB = 12
        const val TIMPANI = 16
    }
}
