package cz.garon.musicgenerator

import android.media.MediaCodec
import android.media.MediaExtractor
import android.media.MediaFormat
import android.net.Uri
import android.os.SystemClock
import android.util.Log
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Export
import cz.garon.musicgenerator.engine.Native
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Recording
import cz.garon.musicgenerator.model.Dial
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.READY_MADE
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import kotlinx.coroutines.runBlocking
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import java.io.File
import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.math.abs
import kotlin.math.log10
import kotlin.math.max

/** The engine on a real Android: instruments from the package, speed, sound, export. */
@RunWith(AndroidJUnit4::class)
class EngineTest {
    private val context = InstrumentationRegistry.getInstrumentation().targetContext
    private val catalog = Catalog.load(context)

    private class Sound(val peak: Float, val level: Double, val gap: Double, val seconds: Double, val print: Long)

    private fun listen(t: Tuning, seconds: Int, seed: Long = 5, offline: Boolean = true): Sound {
        val h = Native.create(context.assets, 48000, seed, 3, 170, offline)
        try {
            Native.set(h, catalog.indices(t), FloatArray(t.mix.size) { t.mix[it].weight }, t.params())
            val b = ByteBuffer.allocateDirect(4800 * 8).order(ByteOrder.nativeOrder())
            val f = b.asFloatBuffer()
            var peak = 0f
            var sum = 0.0
            var quiet = 0
            var gap = 0
            var print = 17L
            val from = SystemClock.elapsedRealtimeNanos()
            repeat(seconds * 10) {
                Native.render(h, b, 4800, 0f)
                var loud = 0f
                for (i in 0 until 9600) {
                    val x = f.get(i)
                    assertTrue(x.isFinite())
                    loud = max(loud, abs(x))
                    sum += x * x
                    if (i % 97 == 0) print = print * 31 + x.toBits()
                }
                peak = max(peak, loud)
                quiet = if (loud < 0.001f) quiet + 1 else 0
                gap = max(gap, quiet)
            }
            return Sound(peak, 10 * log10(sum / (seconds * 96000.0)), gap / 10.0, (SystemClock.elapsedRealtimeNanos() - from) / 1e9, print)
        } finally {
            Native.destroy(h)
        }
    }

    @Test
    fun everyReadyMadeMixtureSounds() {
        for (p in READY_MADE) {
            val s = listen(p.tuning, 12)
            val name = context.getString(p.title)
            Log.i("MusicTest", "%-20s peak %.2f level %.1f dB, %.1f x realtime".format(name, s.peak, s.level, 12 / s.seconds))
            assertTrue("$name: peak ${s.peak}", s.peak in 0.1f..0.9f)
            assertTrue("$name: level ${s.level}", s.level in -32.0..-9.0)
            assertTrue("$name: silent for ${s.gap} s", s.gap < 1.0)
        }
    }

    @Test
    fun sameSeedSameSound() {
        val t = Tuning.of("funk" to 50, "house" to 50)
        val a = listen(t, 10).print
        assertEquals(a, listen(t, 10).print)
        assertNotEquals(a, listen(t, 10, seed = 6).print)
    }

    @Test
    fun everyStyleAndInstrumentHasAName() {
        assertTrue(catalog.styles.size >= 45)
        assertEquals(catalog.styles.size, catalog.styles.map { it.color }.toSet().size)
        val nameless = Native.patches().trim().lines().withIndex().filter { (i, l) -> catalog.instrument(i) == 0 && l.substringAfter('\t') !in listOf("drums", "perc", "fx") }
        assertEquals(emptyList<IndexedValue<String>>(), nameless)
        READY_MADE.forEach { p -> p.tuning.mix.forEach { assertTrue(it.style, catalog.index(it.style) >= 0) } }
        assertEquals("Neonová tramvaj".length > 3, Native.title(3, 0.5f, 0.5f, false).length > 3)
        assertNotEquals(Native.title(3, 0.5f, 0.5f, false), Native.title(3, 0.5f, 0.5f, true))
    }

    @Test
    fun recordingKeepsTheIntroAndChangesSampleForSample() {
        val recording = Recording(catalog)
        val t = Tuning.of("synthwave" to 60, "deephouse" to 40).copy(bpm = 135, metre = 4)
        val target = Tuning.of("swing" to 30, "house" to 70).withShare("house", 0.7012345f).copy(
            mood = 2, rhythm = 1, key = 7, mode = 5, morph = 4, families = 19,
            dials = Dial.entries.associateWith { (it.ordinal + 1) / 15f },
        )
        val rate = 48000
        val frames = rate * 12
        val live = Native.create(context.assets, rate, 42, 3, 170, true)
        val saved = Native.create(context.assets, rate, 5, 3, 170, true)
        try {
            val now = Now()
            val before = ByteBuffer.allocateDirect(frames * 8)
            val after = ByteBuffer.allocateDirect(frames * 8)
            Native.set(live, catalog.indices(t), t.mix.map { it.weight }.toFloatArray(), t.params(), 9)
            Native.render(live, before, rate * 2, 0f)
            Native.set(live, catalog.indices(target), target.mix.map { it.weight }.toFloatArray(), target.params(), 10)
            before.position(rate * 2 * 8)
            Native.render(live, before.slice(), frames - rate * 2, 0f)
            before.rewind()
            val frame = frames - 1L
            assertTrue(Native.now(live, frame, now.v))
            val piece = checkNotNull(recording.read(live, frame, now, 0))
            assertEquals(1, piece.startMode)
            assertEquals(135.0, piece.startBpm, 0.0)
            assertEquals(t, piece.tuning)
            assertEquals(listOf(TuningChange(2, target)), piece.changes)
            recording.play(saved, piece, 11)
            Native.render(saved, after, frames, 0f)
            assertTrue(Native.now(saved, 0, now.v))
            assertEquals(11, now.revision)
            assertEquals(0, now.cue)
            assertEquals(piece, recording.read(saved, 0, now, 0))
            assertTrue(Native.now(saved, frame, now.v))
            assertEquals(1, now.cue)
            assertTrue("PCM differs after replay", before == after)
        } finally {
            Native.destroy(live)
            Native.destroy(saved)
        }
    }

    @Test
    fun savesAWholePiece() = runBlocking {
        val file = File(context.cacheDir, "piece.m4a").apply { createNewFile() }
        val piece = Piece(123456789, 4, 0.5f, 0.5f, Tuning.of("punk" to 1),
            changes = listOf(TuningChange(4, Tuning.of("rock" to 1).copy(bpm = 150))))
        var last = 0f
        val from = SystemClock.elapsedRealtime()
        Export.save(context, catalog, piece, Uri.fromFile(file)) { last = it }
        val took = (SystemClock.elapsedRealtime() - from) / 1000.0
        val x = MediaExtractor().apply { setDataSource(file.path) }
        val f = x.getTrackFormat(0)
        val seconds = f.getLong(MediaFormat.KEY_DURATION) / 1e6
        Log.i("MusicTest", "export %.0f s of music in %.1f s, %d kB, progress %.2f".format(seconds, took, file.length() / 1024, last))
        assertEquals("audio/mp4a-latm", f.getString(MediaFormat.KEY_MIME))
        assertTrue("$seconds s", seconds in 90.0..400.0)
        x.selectTrack(0)
        // It can be decoded again and is not silent.
        val c = MediaCodec.createDecoderByType("audio/mp4a-latm").apply {
            configure(f, null, null, 0)
            start()
        }
        val info = MediaCodec.BufferInfo()
        var loud = 0
        var got = 0
        while (got < 400_000) {
            val i = c.dequeueInputBuffer(10_000)
            if (i >= 0) {
                val n = x.readSampleData(c.getInputBuffer(i)!!, 0)
                c.queueInputBuffer(i, 0, n, x.sampleTime, 0)
                x.advance()
            }
            val o = c.dequeueOutputBuffer(info, 10_000)
            if (o >= 0) {
                val s = c.getOutputBuffer(o)!!.order(ByteOrder.nativeOrder()).asShortBuffer()
                while (s.hasRemaining()) loud = max(loud, abs(s.get().toInt()))
                got += info.size / 4
                c.releaseOutputBuffer(o, false)
            }
        }
        c.release()
        x.release()
        file.delete()
        assertTrue("loudest $loud", loud > 5000)
    }

    @Test
    fun nowTellsWhatIsHeard() {
        val t = Tuning.of("salsa" to 1)
        val h = Native.create(context.assets, 48000, 1, 3, 100, true)
        Native.set(h, catalog.indices(t), floatArrayOf(1f), t.params())
        val b = ByteBuffer.allocateDirect(48000 * 8).order(ByteOrder.nativeOrder())
        repeat(20) { Native.render(h, b, 48000, 0f) }
        val n = Now()
        assertTrue(Native.now(h, 48000L * 10, n.v))
        assertTrue(n.bpm in 60f..240f && n.phase in 0f..1f && n.pieceBars > 10 && n.section in "iapbcskudoe")
        assertTrue(Native.chordAt(h, 48000L * 10).isNotEmpty())
        assertEquals(960000L, Native.position(h))
        Native.destroy(h)
    }
}
