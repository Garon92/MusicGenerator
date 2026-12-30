package cz.garon.musicgenerator.engine

import android.app.ActivityManager
import android.content.Context
import android.os.PowerManager
import android.os.SystemClock
import cz.garon.musicgenerator.model.BAND_GENERATION
import cz.garon.musicgenerator.model.GUEST_GENERATION
import cz.garon.musicgenerator.model.Inspiration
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
        known = { catalog.index(it) >= 0 },
    )
    private val recording = Recording(catalog)
    private val _audible = MutableStateFlow(library.tuning.value)
    val audible: StateFlow<Tuning> = _audible

    private val _phase = MutableStateFlow(Phase.Stopped)
    private val _piece = MutableStateFlow<Piece?>(null)
    private val _number = MutableStateFlow(0)
    private val _cast = MutableStateFlow<Cast?>(null)
    private val _timer = MutableStateFlow<SleepTimer?>(null)
    val phase: StateFlow<Phase> = _phase

    /** The piece that is heard now. */
    val piece: StateFlow<Piece?> = _piece

    /** Grows with every new piece. */
    val number: StateFlow<Int> = _number

    /** The genres that play the music that was asked for last, null = a single one, or a piece where nobody can say who plays what. */
    val cast: StateFlow<Cast?> = _cast
    val timer: StateFlow<SleepTimer?> = _timer
    // Keep the selected recording through rotation in the system file picker.
    internal var pendingExport: Piece? = null
    internal val exporting = MutableStateFlow<Pair<String, Int>?>(null)

    private val native: Long
    // Android holds its own wake lock during audio playback. Only bridge the gap from a
    // media-button request through instrument loading to a moving AudioTrack.
    private val startupLock = context.getSystemService(PowerManager::class.java)
        .newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "MusicGenerator:startup").apply { setReferenceCounted(false) }
    private var applying: Job? = null
    private var resting: Job? = null
    private var before: Tuning? = null         // the shares as they were when a finger took them
    private var seeking: Job? = null
    private var playOnSeek = false
    private var issued = 0
    private var revision = 0
    private var sharesOnly = false            // the last wish has changed nothing but the shares
    private var earlier: List<Piece>? = null
    private var navigatingTo: Long? = null
    private val probe = Now()
    @Volatile private var timerVolume = 1f

    private val speaker = Speaker(object : Speaker.Source {
        override fun ready() = Native.prepared(native)
        override fun render(buffer: ByteBuffer, frames: Int, slack: Float) = Native.render(native, buffer, frames, slack)
        override fun position() = Native.position(native)
        override fun startOver() = Native.startOver(native)
        override fun volume() = timerVolume
        override fun tick(): Boolean {
            tickOnSpeaker()
            return timerVolume < 1f || _timer.value == SleepTimer.EndOfPiece
        }
        override fun started() {
            scope.launch(Dispatchers.Main) {
                if (startupLock.isHeld) startupLock.release()
                if (_phase.value == Phase.Loading) _phase.value = Phase.Playing
            }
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
        Native.sing(native, library.voices.value)
        if (!library.tuning.value.empty) {
            send(library.tuning.value)
            Native.prepare(native)
        }
    }

    private fun memory(): Int {
        val info = ActivityManager.MemoryInfo()
        val manager = context.getSystemService(ActivityManager::class.java)
        manager.getMemoryInfo(info)
        val gb = info.totalMem / 1e9
        return if (manager.isLowRamDevice || gb < 2.5) 60 else if (gb < 5) 110 else 170
    }

    // ---- what the listener does

    /** With no genre chosen there is nothing to play, so the dice choose. */
    fun play() {
        if (library.tuning.value.empty) return roll()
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
        playOnSeek = false
        hush()
        _phase.value = Phase.Stopped
        _timer.value = null
        focus.leave()
        library.write()
    }

    /** Shares under a finger. How loud the genres are follows at once, and the band as soon as the finger rests. */
    fun drag(t: Tuning) {
        if (before == null) before = library.tuning.value
        library.set(t)
        Native.lean(native, catalog.indices(t), t.weights())
        resting?.cancel()
        resting = scope.launch {
            delay(REST)
            settle(t)
        }
    }

    /** The finger has left. The piece goes on with other shares. */
    fun settle() = settle(null)

    /** [next]: what a finger that is still there starts from. */
    private fun settle(next: Tuning?) {
        val old = before ?: return
        before = next
        if (next == null) resting?.cancel()
        val t = library.tuning.value
        if (t == old) return
        applying?.cancel()
        applying = scope.launch {
            seeking?.join()
            send(t)
        }
    }

    /** New shares in one step. */
    fun tune(t: Tuning) {
        drag(t)
        settle()
    }

    /** A new line-up gets a piece of its own on the next beat, with its own metre and intro.
     * Only the shares can change inside a piece, see [settle]. Whoever chooses wants to hear it,
     * so the music starts. Without any genre it falls silent and waits. */
    fun selectGenres(t: Tuning, sound: Boolean = true) {
        library.set(t)
        if (t.empty) return silence()
        queueNext()
        if (sound) play()
    }

    /** Taking a genre away in a pause does not start the music. */
    fun toggleGenre(style: String) {
        val current = library.tuning.value
        val next = current.toggle(style)
        if (next != current) selectGenres(next, sound = _phase.value.wanted || !current.has(style))
    }

    /** The way back to what plays now, for a choice that somebody regrets: the same piece at the same bar. */
    fun returning(): () -> Unit {
        val tuning = library.tuning.value
        val song = _piece.value?.takeIf { it.finalTuning == tuning && _phase.value.wanted }
        val now = Now()
        val bar = if (song != null && now(now)) now.pieceBar else 0
        val sound = _phase.value.wanted
        return { if (song != null) replay(song, bar) else selectGenres(tuning, sound) }
    }

    /** The same song with its rapper or singer, or the band alone. Heard from the next bar. */
    fun sing(on: Boolean) {
        library.sing(on)
        Native.sing(native, on)
    }

    /** A mix out of the blue. */
    fun roll() = selectGenres(Inspiration.next(catalog.styles.map { it.id }, library.tuning.value))

    /** Another piece with the same mix. */
    fun next() {
        if (!library.tuning.value.empty) queueNext()
        play()
    }

    private fun queueNext() {
        abandon(null)
        // Send a pending edit with the skip. The outgoing piece will
        // never play it and must not load a second set of instruments.
        val t = library.tuning.value
        Native.setAndSkip(native, catalog.indices(t), t.weights(), FloatArray(0), nextRevision())
        _cast.value = company(Native.coming(native).asList())
    }

    private fun silence() {
        abandon(null)
        nextRevision()           // the old mix, still on its way, must not come back
        playOnSeek = false
        _piece.value = null
        _cast.value = null
        _audible.value = Tuning.EMPTY
        if (_phase.value.wanted) {
            _phase.value = Phase.Paused
            hush()
        }
        speaker.forget()
    }

    /** Something else is going to play. While nothing is heard, it can start without the rest of the old piece. */
    private fun abandon(next: Piece?) {
        earlier = null
        navigatingTo = null
        before = null
        applying?.cancel()
        seeking?.cancel()
        if (_phase.value == Phase.Playing) return
        speaker.forget()
        if (_piece.value?.seed != next?.seed) _piece.value = null
    }

    /** The piece before this one, or one from the favourites. */
    fun replay(p: Piece, fromBar: Int = 0) {
        abandon(p)
        startRecording(p, fromBar)
    }

    suspend fun map(p: Piece) = withContext(Dispatchers.Default) { recording.map(p) }

    suspend fun chords(p: Piece) = withContext(Dispatchers.Default) { recording.chords(p) }

    private fun startRecording(p: Piece, fromBar: Int = 0) {
        library.set(p.changes.lastOrNull { it.bar <= fromBar }?.tuning ?: p.tuning)
        _cast.value = castOf(p)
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
            if (playOnSeek) play()
        }
    }

    fun previous() {
        // The Recent tab moves every replay to the top. Walk a snapshot so
        // repeated Previous commands still move backwards through A, B, C.
        val list = earlier ?: library.history.value.filterNot { it.seed == _piece.value?.seed }
        val target = list.firstOrNull() ?: _piece.value ?: return
        abandon(target)
        earlier = list.drop(1)
        navigatingTo = target.seed
        startRecording(target)
    }

    fun favourite(): Boolean {
        if (_piece.value == null) return false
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

    /** The screen is on and shows the app: answer quickly. Otherwise save the battery. */
    fun looking(yes: Boolean) {
        speaker.looking = yes
        if (!yes) library.write()
    }

    // ---- what is heard

    fun now(out: Now): Boolean = Native.now(native, speaker.heard(), out.v)

    /** The frame that is just heard. */
    fun heard(): Long = speaker.heard()

    /** The notes that began between two frames, see [Native.struck]. */
    fun struck(after: Long, until: Long, out: FloatArray): Int = Native.struck(native, after, until, out)

    /** The genres that play this piece. */
    fun castOf(p: Piece): Cast? =
        if (p.generation < GUEST_GENERATION) null
        else company(Native.cast(catalog.indices(p.tuning), p.tuning.weights(), p.seed).take(if (p.generation < BAND_GENERATION) 2 else 3))

    private fun company(places: List<Int>) = places.mapNotNull(catalog.styles::getOrNull).takeIf { it.size > 1 }?.let(::Cast)

    /** The chord that sounds now, "" = none. */
    fun chord(): String = Native.chordAt(native, speaker.heard())

    /** A wish on its way: the instruments for it are being loaded. Other shares are heard before that, so nobody has to wait for them. */
    fun busy(): Boolean = seeking?.isActive == true || Native.busy(native) && !(sharesOnly && _phase.value == Phase.Playing)

    val load get() = speaker.load
    val underruns get() = speaker.underruns
    val restarts get() = speaker.restarts
    val rate get() = speaker.rate

    private fun sound() {
        timerVolume = 1f
        startupLock.acquire(30_000L)
        // Resuming is instant, another piece waits for its instruments.
        _phase.value = if (_piece.value != null && !speaker.stale) Phase.Playing else Phase.Loading
        speaker.play(true)
    }

    private fun hush() {
        speaker.play(false)
        if (startupLock.isHeld) startupLock.release()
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

    private fun nextRevision(shares: Boolean = false): Int = reserveRevision().also {
        revision = it
        sharesOnly = shares
    }

    private fun send(t: Tuning) {
        Native.set(native, catalog.indices(t), t.weights(), FloatArray(0), nextRevision(shares = true))
        _cast.value = company(Native.coming(native).asList())
    }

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
                if (library.tuning.value.empty) return@launch
                val old = _piece.value
                val time = if (newPiece || old == null) System.currentTimeMillis() else old.at
                val p = if (newScore || old == null) recording.read(native, frame, heard, time) ?: return@launch else old
                val active = p.changes.getOrNull(heard.cue - 1)?.tuning ?: p.tuning
                _audible.value = active
                // A change written ahead of the speaker must never undo a newer drag.
                if (heard.revision == revision && applying?.isActive != true && before == null) {
                    if (library.tuning.value != active) library.set(active)
                    _cast.value = company(heard.cast.asList())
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
        private const val REST = 350L         // ms without a move, after which a finger is meant to stay

        @Volatile private var instance: Playback? = null

        fun get(context: Context): Playback = instance ?: synchronized(this) { instance ?: Playback(context.applicationContext).also { instance = it } }
    }
}

private fun Tuning.weights() = FloatArray(mix.size) { mix[it].weight }
