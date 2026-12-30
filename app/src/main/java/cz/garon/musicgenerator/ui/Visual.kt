package cz.garon.musicgenerator.ui

import android.os.Build
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.Stable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.compose.LocalLifecycleOwner
import androidx.lifecycle.repeatOnLifecycle
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Playback
import kotlinx.coroutines.delay
import kotlin.math.roundToInt

/** A delay in a LaunchedEffect can still wake the phone while the screen is off. */
@Composable
internal fun WhileResumedEffect(vararg keys: Any?, block: suspend () -> Unit) {
    val lifecycle = LocalLifecycleOwner.current.lifecycle
    LaunchedEffect(lifecycle, *keys) {
        lifecycle.repeatOnLifecycle(Lifecycle.State.RESUMED) { block() }
    }
}

// The ring moves thirty times a second, independent of the display. Old Androids draw it without the graphics processor.
internal val FRAME_MS = if (Build.VERSION.SDK_INT < 29) 50L else 33L

/** What sounds right now: the notes for the ring, slower facts for the texts. */
@Stable
class Pulse {
    private val now = Now()
    private val strokes = FloatArray(5 * 64)
    private var heard = -1L
    private var drawn = 0L
    internal val dance = Dance()

    /** Changes whenever the ring should be drawn again. */
    var frame by mutableLongStateOf(0L)
        private set
    var bar by mutableIntStateOf(0)
        private set
    var bars by mutableIntStateOf(0)
        private set
    var inBar by mutableFloatStateOf(0f)
        private set
    var facts by mutableStateOf<Facts?>(null)
        private set

    /** Somebody raps or sings in this piece, unless the listener does not want it. */
    var voiced by mutableStateOf(false)
        private set

    /** A choice is on its way to the speaker. */
    var turning by mutableStateOf(false)
        private set

    /** It takes unusually long, the instruments are still loading. */
    var waiting by mutableStateOf(false)
        private set
    private var told = 0L
    private var asked = 0L

    data class Facts(val section: Char, val bpm: Int, val chord: String)

    /** [moving] = the ring dances. */
    fun step(time: Long, playback: Playback, moving: Boolean) {
        val has = playback.now(now)
        if (time - told >= 250_000_000L || !moving) {
            told = time
            if (!playback.busy()) asked = 0 else if (asked == 0L) asked = time
            turning = asked != 0L
            waiting = turning && time - asked > 700_000_000L
            if (has) {
                bar = now.pieceBar
                bars = now.pieceBars
                inBar = now.phase.coerceIn(0f, 1f)
                facts = Facts(now.section, now.bpm.roundToInt(), playback.chord())
                voiced = now.voiced
            }
        }
        if (!moving) return
        val frames = playback.heard()
        // After a jump or a pause there is nothing to catch up with.
        if (has && heard in frames - playback.rate / 3..frames) {
            for (i in 0 until playback.struck(heard, frames, strokes)) {
                val (age, kind, key, strength, guest) = strokes.sliceArray(5 * i until 5 * i + 5)
                dance.strike(kind.toInt(), guest.toInt(), key.toInt(), strength, age)
            }
        }
        heard = frames
        dance.step((time - drawn) / 1e9f)
        drawn = time
        frame = time
    }
}

@Composable
fun rememberPulse(playback: Playback, playing: Boolean, still: Boolean, covered: Boolean): Pulse {
    val pulse = remember(playback) { Pulse() }
    if (!covered) WhileResumedEffect(playback, playing, still) {
        do {
            // The last notes ring out in a pause as well.
            val moving = !still && (playing || pulse.dance.ringing)
            pulse.step(System.nanoTime(), playback, moving)
            delay(if (moving) FRAME_MS else 500L)
        } while (playing || moving)
    }
    return pulse
}
