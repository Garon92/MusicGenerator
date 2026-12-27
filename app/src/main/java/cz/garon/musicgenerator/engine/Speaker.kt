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

        /** Volume from 0 to 1, e.g. the sleep timer turns it down. */
        fun volume(): Float

        /** Four times a second while playing. */
        fun tick()

        /** The first sound has left for the speaker. */
        fun started()
    }

    val rate: Int = AudioTrack.getNativeOutputSampleRate(android.media.AudioManager.STREAM_MUSIC).let { if (it == 44100 || it == 48000) it else 48000 }

    private val lock = ReentrantLock()
    private val wake = lock.newCondition()
    // The render loop also reads these between writes, outside the condition lock.
    @Volatile private var wanted = false
    @Volatile private var alive = true

    @Volatile var looking = true
    @Volatile var mixing = false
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
    private val stamp = AudioTimestamp()
    private val buffer: ByteBuffer = ByteBuffer.allocateDirect(rate / 2 * FRAME).order(ByteOrder.nativeOrder()).apply { limit(0) }

    private val thread = Thread({ run() }, "music").apply { start() }

    fun play(on: Boolean) = lock.withLock {
        wanted = on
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
        return heardFrame + ((System.nanoTime() - at) * rate / 1_000_000_000L).coerceIn(0, rate / 2L)
    }

    private fun pause(ms: Long) = lock.withLock { if (wanted && alive) wake.awaitNanos(ms * 1_000_000) }

    private fun run() {
        Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_AUDIO)
        while (true) {
            lock.withLock { while (alive && !wanted) wake.await() }
            if (!alive) break
            while (wanted && !source.ready()) pause(15)
            if (!wanted) continue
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
        var fade = if (resumed) 0f else 1f
        var ticked = 0L
        var moved = System.nanoTime()
        var movedHead = -1L
        val movedFrom = head
        var busyNs = 0L
        var sound = 0L
        t.setVolume(fade * source.volume())
        t.play()
        var first = !resumed
        while (wanted) {
            val size = resize(t)
            measure(t)
            val now = System.nanoTime()
            if (head != movedHead) {
                movedHead = head
                moved = now
            } else if (now - moved > 4_000_000_000L) throw IllegalStateException("the output does not move")
            val room = (size - (written - head)).toInt()
            // Often and little while someone looks, seldom and much when nobody does. A track that stands still, after
            // a pause or a dropout, gets everything that fits: older Androids start it only when it is full to the brim.
            val step = if (now - moved > 60_000_000L) 1 else if (looking) rate / 50 else rate / 2
            if (!buffer.hasRemaining() && room >= step) {
                val frames = minOf(room, buffer.capacity() / FRAME, if (looking) rate / 25 else rate / 2)
                val from = System.nanoTime()
                buffer.clear()
                source.render(buffer, frames, (written - head).toFloat() / rate)
                busyNs += System.nanoTime() - from
                sound += frames
                buffer.position(0).limit(frames * FRAME)
            }
            // A partial write may span a pause. Keep the unaccepted samples until the
            // next pass and keep checking the output clock even if write returns zero.
            if (buffer.hasRemaining()) {
                val n = t.write(buffer, buffer.remaining(), AudioTrack.WRITE_NON_BLOCKING)
                if (n < 0) throw IllegalStateException("write $n")
                if (n == 0) pause(5) else written += n / FRAME
                if (first && n > 0) {
                    first = false
                    source.started()
                }
            } else {
                pause(if (looking || head == movedFrom) 6L else ((step - room) * 1000L / rate + 5).coerceIn(10, 600))
            }
            if (fade < 1f) fade = (fade + 0.08f).coerceAtMost(1f)
            t.setVolume(fade * source.volume())
            if (now - ticked > 250_000_000L) {
                ticked = now
                underruns = t.underrunCount
                if (sound > rate * 2) {
                    load = busyNs.toFloat() / 1e9f / (sound.toFloat() / rate)
                    busyNs = 0
                    sound = 0
                }
                source.tick()
            }
        }
        for (i in 9 downTo 0) {
            t.setVolume(fade * source.volume() * i / 10f)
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
    private fun resize(t: AudioTrack): Int {
        // Keep enough room for the start threshold (rate / 6) even on the mixer screen.
        val foreground = if (mixing) 18 else 30
        val want = if (looking) rate * (foreground + 25 * t.underrunCount.coerceAtMost(4)) / 100 else rate * 2
        if (t.bufferSizeInFrames != want.coerceAtMost(t.bufferCapacityInFrames)) t.setBufferSizeInFrames(want)
        return t.bufferSizeInFrames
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
