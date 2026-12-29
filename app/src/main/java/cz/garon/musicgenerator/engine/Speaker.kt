package cz.garon.musicgenerator.engine

import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioTimestamp
import android.media.AudioTrack
import android.os.Build
import android.os.Process
import android.util.Log
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.util.concurrent.locks.ReentrantLock
import kotlin.concurrent.withLock

/** Frame counts use the actual output rate and the buffer Android was able to allocate. */
internal class OutputSchedule(private val rate: Int) {
    fun target(looking: Boolean, underruns: Int): Int =
        if (looking) rate * (30 + 25 * underruns.coerceIn(0, 4)) / 100 else rate * 2

    // Aim to leave 60% queued for rendering and scheduler jitter, even on a small fallback track.
    fun batch(looking: Boolean, size: Int): Int =
        minOf(if (looking) rate * 80 / 1000 else rate * 800 / 1000, size * 2 / 5).coerceAtLeast(1)

    fun waitMs(missing: Int, looking: Boolean, stalled: Boolean, fading: Boolean, timing: Boolean): Long {
        val limit = when {
            fading -> 12L
            stalled -> 30L
            looking -> 100L
            timing -> 250L
            else -> 800L
        }
        // The output clock advances in bursts. Allow a little for rounding at a burst boundary.
        return (missing * 1000L / rate + 4).coerceIn(8L, limit)
    }
}

/**
 * Keeps the audio output full. The music is written ahead of the speaker on a thread of its own: a third of
 * a second ahead while someone is looking (so that changes are heard soon), two seconds with the screen off
 * (so that the processor can sleep in between).
 */
class Speaker(private val source: Source) {
    interface Source {
        /** True when the music can start, i.e. the instruments are loaded. */
        fun ready(): Boolean
        fun render(buffer: ByteBuffer, frames: Int, slack: Float)
        fun position(): Long

        /** What was written and never heard is gone, see [forget]. */
        fun startOver()

        /** Volume from 0 to 1, e.g. the sleep timer turns it down. */
        fun volume(): Float

        /** Return true when the sleep timer needs frequent checks even with the screen off. */
        fun tick(): Boolean

        /** The first sound has left for the speaker. */
        fun started()
    }

    val rate: Int = AudioTrack.getNativeOutputSampleRate(android.media.AudioManager.STREAM_MUSIC).let { if (it == 44100 || it == 48000) it else 48000 }
    private val schedule = OutputSchedule(rate)

    private val lock = ReentrantLock()
    private val wake = lock.newCondition()
    // The render loop also reads these between writes, outside the condition lock.
    @Volatile private var wanted = false
    @Volatile private var starting = false
    @Volatile var stale = false
        private set
    @Volatile private var alive = true

    // A media button can start the service without ever opening the activity.
    @Volatile var looking = false
        set(value) = lock.withLock {
            field = value
            wake.signal()
        }
    @Volatile var underruns = 0
        private set
    @Volatile var restarts = 0
        private set

    /** Share of one processor core the music takes. */
    @Volatile var load = 0f
        private set

    private var track: AudioTrack? = null
    private var base = 0L                // position of the music at the first frame of the track
    private var written = 0L             // frames given to the track
    private var head = 0L                // frames played, without the wrap at 32 bits
    @Volatile private var heardFrame = 0L
    @Volatile private var heardAt = 0L
    @Volatile private var sentThrough = 0L
    private val stamp = AudioTimestamp()
    private val buffer: ByteBuffer = ByteBuffer.allocateDirect(rate / 2 * FRAME).order(ByteOrder.nativeOrder()).apply { limit(0) }

    private val thread = Thread({ run() }, "music").apply { start() }

    fun play(on: Boolean) = lock.withLock {
        starting = on
        wanted = on
        wake.signalAll()
    }

    /** Another piece comes next. The rest of this one, still waiting in the output, will not be heard. */
    fun forget() = lock.withLock {
        stale = true
        wake.signalAll()
    }

    fun release() {
        lock.withLock {
            alive = false
            wanted = false
            wake.signalAll()
        }
        thread.join(1500)
    }

    /** The frame of the music that is just coming out of the speaker. */
    fun heard(): Long {
        val at = heardAt
        if (at == 0L) return heardFrame
        val elapsed = ((System.nanoTime() - at) * rate / 1_000_000_000L).coerceIn(0, rate.toLong())
        return minOf(heardFrame + elapsed, sentThrough)
    }

    private fun pause(ms: Long, visible: Boolean = looking) = lock.withLock {
        if (wanted && alive && visible == looking) wake.awaitNanos(ms * 1_000_000)
    }

    private fun run() {
        Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO)
        while (true) {
            lock.withLock { while (alive && !wanted) wake.await() }
            if (!alive) break
            while (wanted && !source.ready()) pause(20)
            if (!wanted) continue
            if (stale) {
                stale = false
                drop()
                source.startOver()
            }
            try {
                session()
            } catch (e: IllegalStateException) {      // the output went away, e.g. with a Bluetooth speaker
                Log.w(TAG, "audio output lost", e)
                drop()
                pause(300)
            }
        }
        drop()
    }

    private fun session() {
        val t = track ?: open() ?: return pause(500)
        val resumed = written > 0
        var volume = if (resumed) 0f else source.volume()
        var ticked = 0L
        var timing = false
        val start = System.nanoTime()
        var moved = start
        var movedHead = head
        val movedFrom = head
        var busyNs = 0L
        var sound = 0L
        var visible = looking
        // Even a screen-off start should only have to fill the short buffer before it can play.
        var size = resize(t, visible || !resumed)
        var filling = true
        t.setVolume(volume)
        t.play()
        while (wanted && !stale) {
            measure(t)
            val now = System.nanoTime()
            if (head != movedHead) {
                movedHead = head
                moved = now
                if (starting) {
                    starting = false
                    source.started()
                    ticked = 0L
                }
            } else if (now - moved > 4_000_000_000L) throw IllegalStateException("the output does not move")
            val tick = written > 0 && (ticked == 0L || now - ticked >= 250_000_000L)
            if (tick || visible != looking) {
                visible = looking
                size = resize(t, visible || (!resumed && head == movedFrom))
            }
            if (tick) {
                ticked = now
                if (sound > rate * 2) {
                    load = busyNs.toFloat() / 1e9f / (sound.toFloat() / rate)
                    busyNs = 0
                    sound = 0
                }
                timing = source.tick()
            }
            // A resume fade lasts the same time at every refill cadence.
            val fade = if (resumed) ((now - start) / 120_000_000f).coerceAtMost(1f) else 1f
            val level = fade * source.volume()
            if (volume != level) {
                t.setVolume(level)
                volume = level
            }
            val room = (size - (written - head)).toInt()
            // Older Androids may require a completely full track to start after a pause or dropout.
            val stalled = head == movedFrom || now - moved > 60_000_000L
            val step = schedule.batch(visible, size)
            if (!buffer.hasRemaining() && room > 0 && (room >= step || stalled || filling)) {
                // Refill in one burst but check pause between chunks, even on a slow phone.
                val frames = minOf(room, if (visible) rate / 8 else buffer.capacity() / FRAME)
                filling = room - frames >= rate / 20
                val from = System.nanoTime()
                buffer.clear()
                source.render(buffer, frames, (written - head).toFloat() / rate)
                busyNs += System.nanoTime() - from
                sound += frames
                buffer.position(0).limit(frames * FRAME)
            }
            // A partial write may span a pause. Keep the unaccepted samples until the
            // next pass and keep checking the output clock even if write returns zero.
            if (buffer.hasRemaining() && (room > 0 || stalled)) {
                val n = t.write(buffer, buffer.remaining(), AudioTrack.WRITE_NON_BLOCKING)
                if (n < 0) throw IllegalStateException("write $n")
                if (n == 0) {
                    pause(20, visible)
                } else {
                    written += n / FRAME
                    sentThrough = base + written
                }
            } else {
                pause(schedule.waitMs(step - room, visible, stalled, fade < 1f, timing), visible)
            }
        }
        for (i in 9 downTo 0) {
            t.setVolume(volume * i / 10f)
            Thread.sleep(14)
        }
        t.pause()
        measure(t, force = true)
        heardAt = 0
    }

    private fun open(): AudioTrack? {
        var frames = rate * 5 / 2
        repeat(4) {
            try {
                val t = AudioTrack.Builder()
                    .setAudioAttributes(ATTRIBUTES)
                    .setPerformanceMode(AudioTrack.PERFORMANCE_MODE_POWER_SAVING)
                    .setAudioFormat(AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_FLOAT).setSampleRate(rate).setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).build())
                    .setBufferSizeInBytes(frames * FRAME)
                    .setTransferMode(AudioTrack.MODE_STREAM)
                    .build()
                if (t.state == AudioTrack.STATE_INITIALIZED) {
                    if (Build.VERSION.SDK_INT >= 31) t.setStartThresholdInFrames(rate / 6)
                    base = source.position()
                    written = 0
                    head = 0
                    heardFrame = base
                    heardAt = 0
                    sentThrough = base
                    restarts++
                    track = t
                    return t
                }
                t.release()
            } catch (e: UnsupportedOperationException) {
                Log.w(TAG, "no output with $frames frames", e)
            }
            frames /= 2
        }
        return null
    }

    private fun drop() {
        runCatching { track?.release() }
        track = null
        buffer.limit(0)
        heardAt = 0
        written = 0
    }

    /** The buffer the system uses, longer after every dropout. */
    private fun resize(t: AudioTrack, visible: Boolean): Int {
        underruns = t.underrunCount
        val want = schedule.target(visible, underruns).coerceAtMost(t.bufferCapacityInFrames)
        val actual = t.bufferSizeInFrames
        if (actual == want) return actual
        val resized = t.setBufferSizeInFrames(want)
        return if (resized > 0) resized else actual
    }

    private var stamped = 0L

    private fun measure(t: AudioTrack, force: Boolean = false) {
        val low = t.playbackHeadPosition.toLong() and 0xFFFFFFFFL
        head = (head and 0xFFFFFFFFL.inv()) or low
        if (head + 0x80000000L < written) head += 0x100000000L
        val now = System.nanoTime()
        if (!force && now - stamped < 200_000_000L && heardAt != 0L) return
        stamped = now
        val ok = t.playState == AudioTrack.PLAYSTATE_PLAYING && t.getTimestamp(stamp)
        // The timestamp knows how late a Bluetooth speaker is; the plain position does not.
        val frame = if (ok) stamp.framePosition + (now - stamp.nanoTime) * rate / 1_000_000_000L else head
        heardFrame = base + frame.coerceIn(0, written)
        heardAt = now
    }

    companion object {
        private const val TAG = "Speaker"
        private const val FRAME = 8
        val ATTRIBUTES: AudioAttributes = AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build()
    }
}
