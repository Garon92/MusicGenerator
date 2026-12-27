package cz.garon.musicgenerator.engine

import android.app.ActivityManager
import android.content.Context
import android.os.PowerManager
import android.os.SystemClock
import cz.garon.musicgenerator.model.Library
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch
import java.io.File
import java.nio.ByteBuffer
import kotlin.random.Random

enum class Phase {
    /** Silent, nobody asked for music. */
    Stopped,

    /** Asked for, the instruments are being loaded. */
    Loading,
    Playing,
    Paused,

    /** Quiet while a call or another app sounds; goes on by itself. */
    Interrupted,
    ;

    val wanted get() = this == Loading || this == Playing || this == Interrupted
}

sealed interface SleepTimer {
    /** Quiet at this moment of [SystemClock.elapsedRealtime]. */
    data class At(val time: Long) : SleepTimer
    data object EndOfPiece : SleepTimer
}

/**
 * The music of the whole app. One instance, shared by the screen and by the media service.
 * Call it from the main thread.
 */
class Playback private constructor(private val context: Context) {
    val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    val catalog = Catalog.load(context)
    val library = Library(File(context.filesDir, "library.json"), scope) { catalog.index(it) >= 0 }

    private val _phase = MutableStateFlow(Phase.Stopped)
    private val _piece = MutableStateFlow<Piece?>(null)
    private val _number = MutableStateFlow(0)
    private val _timer = MutableStateFlow<SleepTimer?>(null)
    val phase: StateFlow<Phase> = _phase

    /** The piece that is heard now. */
    val piece: StateFlow<Piece?> = _piece

    /** Grows with every new piece. */
    val number: StateFlow<Int> = _number
    val timer: StateFlow<SleepTimer?> = _timer

    private val native: Long
    private val wakeLock = context.getSystemService(PowerManager::class.java).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "MusicGenerator:play").apply { setReferenceCounted(false) }
    private var applying: Job? = null
    private val probe = Now()
    @Volatile private var timerVolume = 1f

    private val speaker = Speaker(object : Speaker.Source {
        override fun ready(): Boolean = Native.prepared(native).also { if (!it) Native.prepare(native) }
        override fun render(buffer: ByteBuffer, frames: Int, slack: Float) = Native.render(native, buffer, frames, slack)
        override fun position() = Native.position(native)
        override fun volume() = timerVolume
        override fun tick() = tickOnSpeaker()
        override fun started() {
            scope.launch(Dispatchers.Main) { if (_phase.value == Phase.Loading) _phase.value = Phase.Playing }
        }
    })

    private val focus = Focus(context, object : Focus.Listener {
        override fun lost(soon: Boolean) {
            if (!_phase.value.wanted) return
            if (soon) {
                _phase.value = Phase.Interrupted
                hush()
            } else pause()
        }

        override fun back() {
            if (_phase.value == Phase.Interrupted) sound()
        }

        override fun unplugged() = pause()
    })

    init {
        native = Native.create(context.assets, speaker.rate, Random.nextLong(), 3, memory(), false)
        send(library.tuning.value)
        Native.prepare(native)
    }

    private fun memory(): Int {
        val info = ActivityManager.MemoryInfo()
        val manager = context.getSystemService(ActivityManager::class.java)
        manager.getMemoryInfo(info)
        val gb = info.totalMem / 1e9
        return if (manager.isLowRamDevice || gb < 2.5) 60 else if (gb < 5) 110 else 170
    }

    // ---- what the listener does

    fun play() {
        if (_phase.value == Phase.Playing || _phase.value == Phase.Loading) return
        (_timer.value as? SleepTimer.At)?.let { if (it.time - SystemClock.elapsedRealtime() < FADE_MS) sleep(null) }
        when (focus.ask()) {
            Focus.Answer.Granted -> sound()
            Focus.Answer.Later -> _phase.value = Phase.Interrupted
            Focus.Answer.Refused -> Unit
        }
    }

    fun pause() {
        if (!_phase.value.wanted) return
        _phase.value = Phase.Paused
        hush()
    }

    fun toggle() = if (_phase.value.wanted) pause() else play()

    /** Lets go of everything a playing app holds. The next start continues where the music was. */
    fun stop() {
        hush()
        _phase.value = Phase.Stopped
        _timer.value = null
        focus.leave()
        library.write()
    }

    /** New settings; the music turns into them within a few bars. */
    fun tune(t: Tuning) {
        if (t == library.tuning.value) return
        library.set(t)
        applying?.cancel()
        applying = scope.launch {
            delay(120)             // a finger on a slider makes many steps
            send(t)
            _piece.value?.let { p ->         // the piece plays on in the new clothes, and that is how it is remembered
                _piece.value = p.copy(tuning = t)
                library.played(p.copy(tuning = t))
            }
        }
    }

    /** Another piece with the same settings. */
    fun next() {
        flush()
        Native.skip(native)
        play()
    }

    /** The piece before this one, or one from the favourites. */
    fun replay(p: Piece) {
        library.set(p.tuning)
        flush()
        send(p.tuning)
        Native.replay(native, p.seed, p.key)
        play()
    }

    fun previous() {
        val list = library.history.value
        val at = list.indexOfFirst { it.seed == _piece.value?.seed }
        (list.getOrNull(at + 1) ?: _piece.value)?.let { replay(it) }
    }

    fun favourite(): Boolean = _piece.value?.let { library.toggleFavourite(it.copy(at = System.currentTimeMillis())) } ?: false

    fun sleep(t: SleepTimer?) {
        _timer.value = t
        if (t == null) timerVolume = 1f
    }

    /** The screen is on and shows the app: answer quickly. Otherwise save the battery. */
    fun looking(yes: Boolean) {
        speaker.looking = yes
        if (!yes) library.write()
    }

    // ---- what is heard

    fun now(out: Now): Boolean = Native.now(native, speaker.heard(), out.v)
    fun chord(): String = Native.chordAt(native, speaker.heard())

    /** A wish on its way: the instruments for it are being loaded. */
    fun busy(): Boolean = Native.busy(native)
    fun automatic(t: Tuning): FloatArray = Native.automatic(catalog.indices(t), t.weights(), t.automaticExcept().params())

    val load get() = speaker.load
    val underruns get() = speaker.underruns
    val restarts get() = speaker.restarts
    val rate get() = speaker.rate

    private fun sound() {
        timerVolume = 1f
        wakeLock.acquire(12 * 3600_000L)
        _phase.value = Phase.Loading
        speaker.play(true)
        // Resuming is instant, the first start waits for the instruments.
        if (_piece.value != null) _phase.value = Phase.Playing
    }

    private fun hush() {
        speaker.play(false)
        if (wakeLock.isHeld) wakeLock.release()
    }

    private fun flush() {
        if (applying?.isActive == true) {
            applying?.cancel()
            send(library.tuning.value)
        }
    }

    private fun send(t: Tuning) = Native.set(native, catalog.indices(t), t.weights(), t.params())

    private fun tickOnSpeaker() {
        val frame = speaker.heard()
        if (!Native.now(native, frame, probe.v)) return
        val seed = Native.seedAt(native, frame)
        val timer = _timer.value
        if (timer is SleepTimer.At) {
            val left = timer.time - SystemClock.elapsedRealtime()
            timerVolume = (left / FADE_MS.toFloat()).coerceIn(0f, 1f)
            if (left <= 0) scope.launch(Dispatchers.Main) {
                if (_timer.value == timer) {
                    _timer.value = null
                    pause()
                }
            }
        }
        if (seed != _piece.value?.seed || probe.piece != lastPiece) {
            lastPiece = probe.piece
            val p = Piece(seed, probe.home, probe.valence, probe.liveliness, library.tuning.value, System.currentTimeMillis())
            scope.launch(Dispatchers.Main) {
                val had = _piece.value != null
                _piece.value = p
                _number.value++
                library.played(p)
                if (had && _timer.value == SleepTimer.EndOfPiece) {
                    _timer.value = null
                    pause()
                }
            }
        }
    }

    private var lastPiece = -1

    companion object {
        const val FADE_MS = 20_000L

        @Volatile private var instance: Playback? = null

        fun get(context: Context): Playback = instance ?: synchronized(this) { instance ?: Playback(context.applicationContext).also { instance = it } }
    }
}

private fun Tuning.weights() = FloatArray(mix.size) { mix[it].weight }

/** For "Auto" labels: the mood counts, the values set by hand do not. */
private fun Tuning.automaticExcept() = Tuning(mix, mood = mood, rhythm = rhythm)
