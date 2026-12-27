package cz.garon.musicgenerator.engine

import android.app.ActivityManager
import android.content.Context
import android.os.PowerManager
import android.os.SystemClock
import androidx.core.content.edit
import cz.garon.musicgenerator.model.Library
import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.RadioMode
import cz.garon.musicgenerator.model.RadioPlanner
import cz.garon.musicgenerator.model.RadioSession
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.canFocus
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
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
    val library = Library(
        File(context.filesDir, "library.json"), scope,
        hasPart = { part, id -> catalog.style(id)?.supports(part) == true },
        known = { catalog.index(it) >= 0 },
    )
    private val recording = Recording(catalog)
    private val _audible = MutableStateFlow(library.tuning.value)
    val audible: StateFlow<Tuning> = _audible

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
    private val planner = RadioPlanner(catalog.styles.map { it.id }, ::automatic)
    private val _radio = MutableStateFlow<RadioSession?>(null)
    val radio: StateFlow<RadioSession?> = _radio

    private val preferences = context.getSharedPreferences("listening", Context.MODE_PRIVATE)
    private val _mix = MutableStateFlow(ListeningMix.decode(preferences.getString("mix", null)))
    val mix: StateFlow<ListeningMix> = _mix
    private var saveMix: Job? = null

    // Keep the selected recording and levels through rotation in the system file picker.
    internal var pendingExport: Export.Request? = null
    internal val exporting = MutableStateFlow<Pair<String, Int>?>(null)

    private val native: Long
    private val wakeLock = context.getSystemService(PowerManager::class.java).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "MusicGenerator:play").apply { setReferenceCounted(false) }
    private var applying: Job? = null
    private var seeking: Job? = null
    private var playOnSeek = false
    private var issued = 0
    private var revision = 0
    private var radioRevision: Int? = null
    private var earlier: List<Piece>? = null
    private var navigatingTo: Long? = null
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
            playOnSeek = false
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
        Native.mix(native, mix.value)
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
        if (seeking?.isActive == true) {
            playOnSeek = true
            return
        }
        flush()
        (_timer.value as? SleepTimer.At)?.let { if (it.time - SystemClock.elapsedRealtime() < FADE_MS) sleep(null) }
        when (focus.ask()) {
            Focus.Answer.Granted -> sound()
            Focus.Answer.Later -> _phase.value = Phase.Interrupted
            Focus.Answer.Refused -> Unit
        }
    }

    fun pause() {
        playOnSeek = false
        if (!_phase.value.wanted) return
        _phase.value = Phase.Paused
        hush()
    }

    fun toggle() = if (_phase.value.wanted) pause() else play()

    /** Lets go of everything a playing app holds. The next start continues where the music was. */
    fun stop() {
        flushMix()
        playOnSeek = false
        hush()
        stopRadio(restore = true)
        _phase.value = Phase.Stopped
        _timer.value = null
        focus.leave()
        library.write()
    }

    /** New settings; the music turns into them within a few bars. */
    fun tune(t: Tuning) {
        if (t == library.tuning.value) return
        clearRadio()
        library.set(t)
        applying?.cancel()
        applying = scope.launch {
            delay(120)             // a finger on a slider makes many steps
            seeking?.join()
            send(t)
        }
    }

    /** Radio runs on the composer's clock. No wall-clock wakeups or changes during a pause. */
    fun startRadio(mode: RadioMode, bars: Int) {
        val old = _radio.value
        val home = old?.home ?: library.tuning.value
        if (mode == RadioMode.Focus && !home.canFocus) return
        flush()
        if (clearRadio()) send(library.tuning.value)
        val session = if (old?.mode == mode) old.copy(bars = bars) else planner.start(home, mode, bars, library.tuning.value)
        _radio.value = session
        if (seeking?.isActive != true) plan(session)
        if (old == null) play()
    }

    fun radioLeft() = Native.radioLeft(native)

    fun advanceRadio() {
        val session = _radio.value ?: return
        val id = radioRevision ?: return
        if (radioLeft() >= 0) plan(session, id, 0)
        play()
    }

    fun stopRadio(restore: Boolean) {
        val session = _radio.value ?: return
        val current = library.tuning.value
        val keep = if (restore) session.home else current
        val buffered = clearRadio()
        library.set(keep)
        if (buffered || current != keep) send(keep)
    }

    /** True if a new setting has already been rendered into the audio buffer. */
    private fun clearRadio(): Boolean {
        if (_radio.value == null) return false
        val buffered = !Native.cancelRadio(native) && radioRevision != null
        radioRevision = null
        _radio.value = null
        return buffered
    }

    private fun plan(session: RadioSession, id: Int = reserveRevision(), bars: Int = session.bars) {
        val t = session.upcoming.first()
        radioRevision = id
        Native.planRadio(native, catalog.indices(t), t.weights(), t.params(catalog::index), id, bars)
    }

    /** Another piece with the same settings. */
    fun next() {
        earlier = null
        navigatingTo = null
        if (seeking?.isActive == true) {
            seeking?.cancel()
            applying?.cancel()
            send(library.tuning.value)
            _radio.value?.let { plan(it) }
        } else flush()
        Native.skip(native)
        play()
    }

    /** The piece before this one, or one from the favourites. */
    fun replay(p: Piece, fromBar: Int = 0) {
        earlier = null
        navigatingTo = null
        startRecording(p, fromBar)
    }

    suspend fun map(p: Piece) = withContext(Dispatchers.Default) { recording.map(p) }

    suspend fun chords(p: Piece) = withContext(Dispatchers.Default) { recording.chords(p) }

    private fun startRecording(p: Piece, fromBar: Int = 0) {
        clearRadio()
        applying?.cancel()
        seeking?.cancel()
        library.set(p.changes.lastOrNull { it.bar <= fromBar }?.tuning ?: p.tuning)
        val id = nextRevision()
        if (fromBar <= 0) {
            recording.play(native, p, id)
            play()
            return
        }
        // Scoring a long piece can take more than one UI frame. The ticket
        // prevents a superseded native call from undoing a later command.
        val ticket = Native.reserveJump(native)
        playOnSeek = true
        seeking = scope.launch {
            withContext(Dispatchers.Default) { recording.play(native, p, id, fromBar, ticket) }
            seeking = null
            _radio.value?.let { plan(it) }
            if (playOnSeek) play()
        }
    }

    fun previous() {
        // The Recent tab moves every replay to the top. Walk a snapshot so
        // repeated Previous commands still move backwards through A, B, C.
        val list = earlier ?: library.history.value.filterNot { it.seed == _piece.value?.seed }
        val target = list.firstOrNull() ?: _piece.value ?: return
        earlier = list.drop(1)
        navigatingTo = target.seed
        startRecording(target)
    }

    fun favourite(): Boolean {
        // A transition can reach the listener between two speaker ticks. Take
        // the snapshot now so the previous favourite is not toggled by mistake.
        val frame = speaker.heard()
        val now = Now()
        if (!Native.now(native, frame, now.v)) return false
        val heard = recording.read(native, frame, now, System.currentTimeMillis()) ?: return false
        return library.toggleFavourite(heard)
    }

    fun sleep(t: SleepTimer?) {
        _timer.value = t
        if (t == null) timerVolume = 1f
    }

    /** A fader never changes the score, interrupts a radio programme or requests a new bar. */
    fun setMix(value: ListeningMix) {
        if (value == _mix.value) return
        Native.mix(native, value)
        _mix.value = value
        saveMix?.cancel()
        saveMix = scope.launch {
            delay(250)
            saveMix = null
            preferences.edit { putString("mix", value.encode()) }
        }
    }

    private fun flushMix() {
        saveMix?.cancel() ?: return
        saveMix = null
        preferences.edit { putString("mix", mix.value.encode()) }
    }

    fun mixing(visible: Boolean) {
        speaker.mixing = visible
    }

    /** The screen is on and shows the app: answer quickly. Otherwise save the battery. */
    fun looking(yes: Boolean) {
        speaker.looking = yes
        if (!yes) {
            flushMix()
            library.write()
        }
    }

    // ---- what is heard

    fun now(out: Now): Boolean = Native.now(native, speaker.heard(), out.v)
    fun chord(): String = Native.chordAt(native, speaker.heard())

    /** A wish on its way: the instruments for it are being loaded. */
    fun busy(): Boolean = seeking?.isActive == true || Native.busy(native)
    fun automatic(t: Tuning): FloatArray = Native.automatic(catalog.indices(t), t.weights(), t.automaticExcept().params(catalog::index))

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

    // Revisions travel in Now's float array. Keep them exactly representable.
    private fun reserveRevision(): Int {
        issued = (issued + 1) and 0xffffff
        return issued
    }

    private fun nextRevision(): Int = reserveRevision().also { revision = it }

    private fun send(t: Tuning) = Native.set(native, catalog.indices(t), t.weights(), t.params(catalog::index), nextRevision())

    private fun tickOnSpeaker() {
        val frame = speaker.heard()
        if (!Native.now(native, frame, probe.v)) return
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
        if (probe.piece != lastPiece || probe.cue != lastCue || probe.revision != lastRevision) {
            val newPiece = probe.piece != lastPiece
            val newScore = newPiece || probe.revision != lastRevision
            lastPiece = probe.piece
            lastCue = probe.cue
            lastRevision = probe.revision
            val heard = Now(probe.v.copyOf())
            scope.launch(Dispatchers.Main) {
                val old = _piece.value
                val time = if (newPiece || old == null) System.currentTimeMillis() else old.at
                val p = if (newScore || old == null) recording.read(native, frame, heard, time) ?: return@launch else old
                val active = p.changes.getOrNull(heard.cue - 1)?.tuning ?: p.tuning
                _audible.value = active
                // Advance only after the listener actually hears the planned
                // revision. Old ticks cannot bring a cancelled station back.
                val station = _radio.value
                if (station != null && heard.revision == radioRevision) {
                    revision = heard.revision
                    val next = planner.advance(station)
                    _radio.value = next
                    plan(next)
                }
                // A change written ahead of the speaker must never undo a newer drag.
                if (heard.revision == revision && applying?.isActive != true && library.tuning.value != active) {
                    library.set(active, persist = station == null)
                }
                if (newScore) {
                    _piece.value = p
                    library.played(p)
                }
                if (!newPiece) return@launch
                if (heard.revision == revision) {
                    if (navigatingTo != p.seed) earlier = null
                    navigatingTo = null
                }
                _number.value++
                if (old != null && !old.sameVersion(p) && _timer.value == SleepTimer.EndOfPiece) {
                    _timer.value = null
                    pause()
                }
            }
        }
    }

    private var lastPiece = -1
    private var lastCue = -1
    private var lastRevision = -1

    companion object {
        const val FADE_MS = 20_000L

        @Volatile private var instance: Playback? = null

        fun get(context: Context): Playback = instance ?: synchronized(this) { instance ?: Playback(context.applicationContext).also { instance = it } }
    }
}

private fun Tuning.weights() = FloatArray(mix.size) { mix[it].weight }

/** For "Auto" labels: the mood counts, the values set by hand do not. */
private fun Tuning.automaticExcept() = Tuning(mix, mood = mood, rhythm = rhythm, band = band)
