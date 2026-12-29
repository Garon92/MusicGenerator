package cz.garon.musicgenerator.ui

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
import kotlin.math.max
import kotlin.math.roundToInt

/** A delay in a LaunchedEffect can still wake the phone while the screen is off. */
@Composable
internal fun WhileResumedEffect(vararg keys: Any?, block: suspend () -> Unit) {
    val lifecycle = LocalLifecycleOwner.current.lifecycle
    LaunchedEffect(lifecycle, *keys) {
        lifecycle.repeatOnLifecycle(Lifecycle.State.RESUMED) { block() }
    }
}

// The ribbon moves up to 20 times a second, independent of the display refresh rate.
internal const val FRAME_MS = 50L

/** What sounds right now: smooth levels for the ribbon, slower facts for the texts. */
@Stable
class Pulse {
    private val now = Now()
    var bass = 0f
        private set
    var mid = 0f
        private set
    var high = 0f
        private set
    var phase = 0f
        private set

    /** Changes whenever the ribbon should be drawn again. */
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

    /** A choice is on its way to the speaker. */
    var turning by mutableStateOf(false)
        private set

    /** It takes unusually long, the instruments are still loading. */
    var waiting by mutableStateOf(false)
        private set
    private var told = 0L
    private var asked = 0L

    data class Facts(val section: Char, val bpm: Int, val chord: String)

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
            }
        }
        if (!moving) return
        fun follow(level: Float, old: Float) = level.coerceIn(0f, 1f).let { old + (it * it - old) * if (it * it > old) .72f else .25f }
        bass = follow(if (has) now.low * 1.5f else 0f, bass)
        mid = follow(if (has) now.mid * 1.5f else 0f, mid)
        high = follow(if (has) max(now.level(Now.HATS), now.level(Now.CYMBALS)) * 2.4f else 0f, high)
        phase += .025f + .04f * bass + .02f * mid
        frame = time
    }
}

@Composable
fun rememberPulse(playback: Playback, playing: Boolean, still: Boolean, covered: Boolean): Pulse {
    val pulse = remember(playback) { Pulse() }
    if (!covered) WhileResumedEffect(playback, playing, still) {
        val moving = playing && !still
        do {
            pulse.step(System.nanoTime(), playback, moving)
            delay(if (moving) FRAME_MS else 500L)
        } while (playing)
    }
    return pulse
}
