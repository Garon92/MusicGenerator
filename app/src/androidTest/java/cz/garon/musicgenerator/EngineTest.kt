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
import cz.garon.musicgenerator.engine.Family
import cz.garon.musicgenerator.engine.Native
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Recording
import cz.garon.musicgenerator.model.CURRENT_GENERATION
import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.MixPart
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.READY_MADE
import cz.garon.musicgenerator.model.SongMap
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import cz.garon.musicgenerator.ui.SIGNS
import cz.garon.musicgenerator.ui.Words
import kotlinx.coroutines.runBlocking
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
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

    /** The piece as it would have been saved once it was heard. A song brings a key of its own. */
    private fun Piece.heard(): Piece {
        val h = Native.create(context.assets, 48000, 13, 3, 170, true)
        try {
            Recording(catalog).play(h, this)
            Native.render(h, ByteBuffer.allocateDirect(4800 * 8).order(ByteOrder.nativeOrder()), 4800, 0f)
            val now = Now()
            assertTrue(Native.now(h, 0, now.v))
            return copy(key = now.startKey)
        } finally {
            Native.destroy(h)
        }
    }

    private fun listen(t: Tuning, seconds: Int, seed: Long = 5, offline: Boolean = true): Sound {
        val h = Native.create(context.assets, 48000, seed, 3, 170, offline)
        try {
            Native.set(h, catalog.indices(t), FloatArray(t.mix.size) { t.mix[it].weight }, FloatArray(0))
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
    fun popPianoKeepsBothHandsAndMakesRoomForTheBand() {
        val recording = Recording(catalog)
        for (piano in listOf(35, 50, 65)) {
            val tuning = Tuning.of("piano" to piano, "pop" to 100 - piano)
            val piece = Piece(7, 4, 0.5f, 0.5f, tuning, generation = 12)      // the last one that played all the genres at once
            val score = checkNotNull(recording.map(piece))
            for (part in MixPart.entries) {
                val expected = piano < 50 || part == MixPart.Lead || part == MixPart.Backing
                assertEquals("$piano % piano, $part", expected, score.audible(ListeningMix().toggleSolo(part)))
            }
            val sound = listen(tuning, 12, seed = 7)
            assertTrue("peak ${sound.peak}", sound.peak in 0.1f..0.9f)
            assertTrue("level ${sound.level}", sound.level in -32.0..-9.0)
        }
    }

    @Test
    fun thirdGenreCanColourThePianoOrSupplyTheBreak() {
        val recording = Recording(catalog)
        val accent = Tuning.of("piano" to 48, "pop" to 47, "funk" to 5)
        val band = Tuning.of("piano" to 43, "pop" to 35, "dnb" to 22)
        val drums = ListeningMix().toggleSolo(MixPart.Drums)
        val solo = checkNotNull(recording.map(Piece(926, 4, 0.5f, 0.5f, accent, generation = 12)))
        val trio = checkNotNull(recording.map(Piece(926, 4, 0.5f, 0.5f, band, generation = 12)))
        assertFalse(solo.audible(drums))
        assertTrue(trio.audible(drums))
        assertTrue(trio.audible(ListeningMix().toggleSolo(MixPart.Bass)))
        assertTrue(trio.audible(ListeningMix().toggleSolo(MixPart.Lead)))
        assertTrue(trio.bars.first().bpm in 160.0..183.0)
        assertNotEquals(listen(accent, 12, 926).print, listen(band, 12, 926).print)
    }

    /** The seed and the shares say who plays a piece and who wrote it, before it is played and after it was saved. */
    @Test
    fun threeGenresPlayTogether() {
        val recording = Recording(catalog)
        val trio = Tuning.of("reggae" to 50, "bossa" to 30, "jazz" to 20)
        val weights = trio.mix.map { it.weight }.toFloatArray()
        val writers = IntArray(3)
        for (seed in 1L..60L) {
            val three = Native.cast(catalog.indices(trio), weights, seed).map { catalog.indices(trio).indexOf(it) }
            assertEquals("seed $seed: $three", listOf(0, 1, 2), three.sorted())
            writers[three[0]]++
        }
        assertTrue("wrote ${writers.toList()}", writers[0] in 20..40 && writers[1] in 9..28 && writers[2] in 4..22)
        assertEquals(listOf(catalog.index("jazz"), -1, -1), Native.cast(intArrayOf(catalog.index("jazz")), floatArrayOf(1f), 5).toList())

        val h = Native.create(context.assets, 48000, 13, 3, 170, true)
        try {
            Native.set(h, catalog.indices(trio), weights, FloatArray(0))
            val coming = Native.coming(h).toList()
            val pcm = ByteBuffer.allocateDirect(48000 * 8).order(ByteOrder.nativeOrder())
            Native.render(h, pcm, 48000, 0f)
            val now = Now()
            assertTrue(Native.now(h, 0, now.v))
            assertEquals(coming, now.cast.toList())
            val piece = checkNotNull(recording.read(h, 0, now, 0))
            assertEquals(coming, Native.cast(catalog.indices(piece.tuning), piece.tuning.mix.map { it.weight }.toFloatArray(), piece.seed).toList())
            // Whoever wrote the piece sits in the band, and nobody who has not been invited does.
            val chairs = (0 until Now.ROLES).map(now::assigned).filter { it >= 0 }.toSet()
            assertTrue("$chairs", now.cast[0] in chairs && chairs.size > 1 && chairs.all { it in now.cast.toList() })
            // Nobody can say who plays what in the oldest pieces.
            recording.play(h, piece.copy(generation = 12))
            repeat(6) { Native.render(h, pcm, 48000, 0f) }
            assertTrue(Native.now(h, Native.position(h), now.v))
            assertEquals(12, now.generation)
            assertEquals(listOf(-1, -1, -1), now.cast.toList())
        } finally {
            Native.destroy(h)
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
    fun listeningMixChangesTheSoundAndMetersButLeavesTheScoreAlone() {
        val recording = Recording(catalog)
        val piece = Piece(1701, 4, 0.5f, 0.5f, Tuning.of("house" to 1)).heard()
        val map = checkNotNull(recording.map(piece))
        val normal = ListeningMix()
        val silent = MixPart.entries.fold(normal) { mix, part -> mix.toggleMute(part) }
        val solo = silent.toggleSolo(MixPart.Bass)
        assertTrue(map.audible(normal))
        assertFalse(map.audible(silent))
        assertTrue(map.audible(solo))

        // Jump into a bar that actually has both instruments, regardless of intro length.
        val both = (1 shl MixPart.Drums.ordinal) or (1 shl MixPart.Bass.ordinal)
        val target = map.bars.indexOfFirst { it.parts and both == both }
        assertTrue(target >= 0)
        val frames = 48000 * 3
        fun render(mix: ListeningMix?): ByteBuffer {
            val handle = Native.create(context.assets, 48000, 13, 3, 170, true)
            try {
                if (mix != null) Native.mix(handle, mix)
                recording.play(handle, piece, 17, target)
                val pcm = ByteBuffer.allocateDirect(frames * 8).order(ByteOrder.nativeOrder())
                Native.render(handle, pcm, frames, 0f)
                val now = Now()
                assertTrue(Native.now(handle, 0, now.v))
                assertEquals(target, now.pieceBar)
                assertEquals(17, now.revision)
                assertTrue(piece.sameVersion(checkNotNull(recording.read(handle, 0, now, 0))))
                if (mix == solo) {
                    var bass = 0f
                    for (frame in 0 until frames step 1200) {
                        assertTrue(Native.now(handle, frame.toLong(), now.v))
                        bass = max(bass, now.level(Now.BASS))
                        for (channel in 0 until Now.PARTS) {
                            if (channel != Now.BASS) assertEquals(0f, now.level(channel), 0f)
                        }
                    }
                    assertTrue("missing bass meter", bass > 0f)
                }
                return pcm
            } finally {
                Native.destroy(handle)
            }
        }

        val original = render(null)
        assertEquals(original, render(normal))
        val muted = render(silent).asFloatBuffer()
        assertTrue("sound leaked through mute", (0 until muted.limit()).all { muted.get(it) == 0f })
        val isolated = render(solo)
        assertNotEquals(original, isolated)
        val samples = isolated.asFloatBuffer()
        assertTrue("missing bass audio", (0 until samples.limit()).any { abs(samples.get(it)) > 0.001f })
    }

    @Test
    fun drumAndBassSurvivesRecording() {
        val t = Tuning.of("dnb" to 1)
        val frames = 48000 * 12
        val recording = Recording(catalog)
        val live = Native.create(context.assets, 48000, 1701, 3, 170, true)
        val saved = Native.create(context.assets, 48000, 73, 3, 170, true)
        try {
            val before = ByteBuffer.allocateDirect(frames * 8)
            val after = ByteBuffer.allocateDirect(frames * 8)
            Native.set(live, catalog.indices(t), floatArrayOf(1f), FloatArray(0))
            Native.render(live, before, frames, 0f)
            val now = Now()
            val frame = frames - 1L
            assertTrue(Native.now(live, frame, now.v))
            assertEquals(catalog.index("dnb"), now.assigned(Now.KICK))
            val piece = checkNotNull(recording.read(live, frame, now, 0))
            assertEquals(t, piece.tuning)
            assertEquals(CURRENT_GENERATION, piece.generation)
            recording.play(saved, piece, 2)
            Native.render(saved, after, frames, 0f)
            assertEquals(before, after)
        } finally {
            Native.destroy(live)
            Native.destroy(saved)
        }
    }

    @Test
    fun everyStyleHasANameAColourAndASign() {
        assertEquals(150, catalog.styles.size)
        val menu = catalog.groups.values.flatten()
        assertEquals(12, catalog.featured.size)
        assertEquals(Family.entries, catalog.groups.keys.toList())
        assertEquals(catalog.styles.size, menu.size)
        assertEquals(catalog.styles.toSet(), menu.toSet())
        assertEquals(menu.size, menu.map { context.getString(it.title) }.toSet().size)
        menu.forEach { assertEquals(it.index, catalog.index(it.id)) }
        assertEquals(catalog.styles.size, catalog.styles.map { it.color }.toSet().size)
        assertEquals(catalog.styles.map { it.id }.toSet(), SIGNS.keys)
        assertEquals(SIGNS.size, SIGNS.values.toSet().size)
        READY_MADE.forEach { p -> p.tuning.mix.forEach { assertTrue(it.style, catalog.index(it.style) >= 0) } }
        assertEquals("Neonová tramvaj".length > 3, Native.title(3, 0.5f, 0.5f, false).length > 3)
        assertNotEquals(Native.title(3, 0.5f, 0.5f, false), Native.title(3, 0.5f, 0.5f, true))
    }

    @Test
    fun industrialPlaysAloneAndInATechnoMix() {
        val style = checkNotNull(catalog.style("industrial"))
        assertEquals(Family.Electronic, style.family)
        val industrial = Tuning.of(style.id to 1)
        val mix = industrial.toggle("techno").divided(0, 0.6f)
        assertEquals("Industrial 60 % · Techno 40 %", Words.mix(context.resources, catalog, mix))
        val indices = catalog.indices(mix)
        assertEquals(style.index, indices[0])
        assertEquals(catalog.index("techno"), indices[1])
        val a = listen(industrial, 8)
        val b = listen(mix, 8)
        for (sound in listOf(a, b)) {
            assertTrue("peak ${sound.peak}", sound.peak in 0.1f..0.9f)
            assertTrue("silent for ${sound.gap} s", sound.gap < 1.0)
        }
        assertNotEquals(a.print, b.print)
        assertNotEquals(listen(Tuning.of("techno" to 1), 8).print, b.print)
    }

    @Test
    fun automaticArrangementDrawsOnlyFromSelectedGenres() {
        val selected = Tuning.of("techno" to 45, "house" to 30, "dub" to 25)
        val old = selected.toJson()
            .put("bpm", 56).put("families", 256)
            .put("band", org.json.JSONObject().put("lead", "celtic").put("bass", "funk"))
        val t = checkNotNull(Tuning.from(old))
        assertEquals(selected, t)
        val h = Native.create(context.assets, 48000, 13, 3, 170, true)
        try {
            val indices = catalog.indices(t)
            Native.set(h, indices, t.mix.map { it.weight }.toFloatArray(), FloatArray(0))
            val b = ByteBuffer.allocateDirect(48000 * 8)
            Native.render(h, b, 48000, 0f)
            val now = Now()
            assertTrue(Native.now(h, 0, now.v))
            assertTrue(now.bpm > 100)
            for (role in 0 until Now.ROLES) {
                val style = now.assigned(role)
                assertTrue("role $role of $t used $style", style == -1 || style in indices)
            }
            assertEquals(t, checkNotNull(Recording(catalog).read(h, 0, now, 0)).tuning)
        } finally {
            Native.destroy(h)
        }
    }

    @Test
    fun recordingKeepsTheIntroAndChangesSampleForSample() {
        val recording = Recording(catalog)
        val t = Tuning.of("synthwave" to 60, "deephouse" to 40)
        val target = Tuning.of("swing" to 30, "house" to 70).divided(0, 0.2987655f)
        val rate = 48000
        val frames = rate * 12
        val live = Native.create(context.assets, rate, 42, 3, 170, true)
        val saved = Native.create(context.assets, rate, 5, 3, 170, true)
        try {
            val now = Now()
            val before = ByteBuffer.allocateDirect(frames * 8)
            val after = ByteBuffer.allocateDirect(frames * 8)
            Native.set(live, catalog.indices(t), t.mix.map { it.weight }.toFloatArray(), FloatArray(0), 9)
            Native.render(live, before, rate * 2, 0f)
            Native.set(live, catalog.indices(target), target.mix.map { it.weight }.toFloatArray(), FloatArray(0), 10)
            before.position(rate * 2 * 8)
            Native.render(live, before.slice(), frames - rate * 2, 0f)
            before.rewind()
            val frame = frames - 1L
            assertTrue(Native.now(live, 0, now.v))
            assertEquals(CURRENT_GENERATION, now.generation)
            assertTrue(Native.now(live, frame, now.v))
            val piece = checkNotNull(recording.read(live, frame, now, 0))
            assertEquals(CURRENT_GENERATION, piece.generation)
            assertEquals(1, piece.startMode)
            assertTrue(piece.startBpm in 70.0..160.0)
            assertEquals(t, piece.tuning)
            assertEquals(target, piece.changes.single().tuning)
            assertTrue(piece.changes.single().bar in 1..2)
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
    fun replayKeepsEachGenerationAcrossRecordedChanges() {
        val recording = Recording(catalog)
        val t = Tuning.of("chiptune" to 1)
        val changed = Tuning.of("house" to 1)
        val piece = Piece(42, 4, 0.5f, 0.5f, t, startBpm = 180.0, changes = listOf(TuningChange(2, changed)))
        val frames = 48000 * 5
        val buffer = ByteBuffer.allocateDirect(frames * 8)
        val replay = ByteBuffer.allocateDirect(frames * 8)
        for (generation in 1..CURRENT_GENERATION) {
            val saved = piece.copy(generation = generation)
            val h = Native.create(context.assets, 48000, 13, 3, 170, true)
            val recorded = try {
                recording.play(h, saved, 17)
                Native.render(h, buffer, frames, 0f)
                fun read(frame: Long, cue: Int): Piece {
                    val now = Now()
                    assertTrue(Native.now(h, frame, now.v))
                    assertEquals(17, now.revision)
                    assertEquals(cue, now.cue)
                    assertEquals(generation, now.generation)
                    val heard = checkNotNull(recording.read(h, frame, now, 0))
                    assertEquals(generation, heard.generation)
                    assertTrue(saved.sameVersion(heard))
                    return heard
                }
                read(0L, 0)
                read(frames - 1L, 1)
            } finally {
                Native.destroy(h)
            }
            val other = Native.create(context.assets, 48000, 73, 3, 170, true)
            try {
                recording.play(other, recorded)
                Native.render(other, replay, frames, 0f)
                assertEquals("generation $generation changed after replay", buffer, replay)
            } finally {
                Native.destroy(other)
            }
        }
    }

    @Test
    fun soloMelodyAtTheSecondChorusUsesTheSavedComposer() {
        val recording = Recording(catalog)
        val tuning = Tuning.of("pop" to 1)
        val fresh = Piece(1701, 4, 0.5f, 0.5f, tuning)
        val solo = ListeningMix().toggleSolo(MixPart.Lead)
        fun chorus(piece: Piece): ByteBuffer {
            val map = checkNotNull(recording.map(piece))
            val bar = map.sections.filter { map.bars[it].section == 'b' }[1]
            val frames = ((map.time(bar + 2) - map.time(bar)) * 48).toInt()
            val pcm = ByteBuffer.allocateDirect(frames * 8).order(ByteOrder.nativeOrder())
            val h = Native.create(context.assets, 48000, 13, 3, 170, true)
            try {
                Native.mix(h, solo)
                recording.play(h, piece, fromBar = bar)
                Native.render(h, pcm, frames, 0f)
                val now = Now()
                assertTrue(Native.now(h, 0, now.v))
                assertEquals(piece.generation, now.generation)
                assertEquals(bar, now.pieceBar)
                val samples = pcm.asFloatBuffer()
                assertTrue("silent chorus melody", (0 until samples.limit()).any { abs(samples.get(it)) > 0.001f })
                return pcm
            } finally {
                Native.destroy(h)
            }
        }
        val saved = fresh.copy(generation = 5)
        val before = chorus(saved)
        val after = chorus(fresh)
        assertNotEquals(before, after)
        assertEquals(before, chorus(saved))
        assertEquals(after, chorus(fresh))
    }

    @Test
    fun newSongFormsVaryBySeedAndRepeatExactly() {
        val recording = Recording(catalog)
        // Compare actual sections, including adjacent parts that have the same letter.
        fun structure(map: SongMap) = map.sections.mapIndexed { i, first ->
            val end = map.sections.getOrNull(i + 1) ?: map.bars.size
            val section = map.bars[first].section
            for (bar in first until end) {
                assertEquals(section, map.bars[bar].section)
                assertEquals(bar - first, map.bars[bar].inSection)
            }
            section to (end - first)
        }
        for (style in listOf("pop", "house")) {
            val tuning = Tuning.of(style to 1)
            val forms = mutableSetOf<List<Pair<Char, Int>>>()
            var differentFromDrumGeneration = false
            for (seed in 1L..12L) {
                val piece = Piece(seed, 4, 0.5f, 0.5f, tuning)
                val map = checkNotNull(recording.map(piece))
                val form = structure(map)
                assertEquals(0, map.sections.first())
                assertEquals(map.bars, checkNotNull(recording.map(piece)).bars)
                forms += form
                val old = checkNotNull(recording.map(piece.copy(generation = 3)))
                if (structure(old) != form) differentFromDrumGeneration = true
            }
            assertTrue("$style always has the same structure", forms.size > 1)
            assertTrue("$style still uses only the old forms", differentFromDrumGeneration)
        }
    }

    @Test
    fun mapAndSeekAgreeAtARecordedChangeInEveryGeneration() {
        val recording = Recording(catalog)
        val opening = Tuning.of("synthwave" to 1)
        val middle = Tuning.of("chiptune" to 1)
        val later = Tuning.of("house" to 3, "techno" to 1)
        for (generation in 1..CURRENT_GENERATION) {
            val base = Piece(
                1701, 3, 0.5f, 0.5f, opening, startMode = 1, startBpm = 137.25,
                changes = listOf(TuningChange(4, middle)), generation = generation,
            ).heard()
            // Choose a real section boundary in this version, leaving room for the first genre change.
            val plan = checkNotNull(recording.map(base))
            val change = plan.sections.filter { it >= 10 }.minBy { abs(it - plan.bars.size / 2) }
            val target = change - 2
            val saved = base.copy(changes = base.changes + TuningChange(change, later))
            val start = SystemClock.elapsedRealtimeNanos()
            val map = checkNotNull(recording.map(saved))
            val mapMs = (SystemClock.elapsedRealtimeNanos() - start) / 1e6
            assertTrue(change in map.sections)
            assertEquals(0L, map.bars.first().startMs)
            assertTrue(map.bars.any { it.activity > 0f })
            for ((i, bar) in map.bars.withIndex()) {
                // In 4/4 each bar spans four quarter notes. The two endpoints round independently.
                assertEquals(240_000.0 / bar.bpm, (map.time(i + 1) - bar.startMs).toDouble(), 1.0)
            }
            val changeFrame = (map.time(change) - map.time(target)) * 48
            val frames = changeFrame.toInt() + 4800
            val buffer = ByteBuffer.allocateDirect(frames * 8).order(ByteOrder.nativeOrder())
            val h = Native.create(context.assets, 48000, 13, 3, 170, true)
            try {
                val from = SystemClock.elapsedRealtimeNanos()
                recording.play(h, saved, 29, target)
                val seekMs = (SystemClock.elapsedRealtimeNanos() - from) / 1e6
                Log.i("MusicTest", "generation $generation, map ${map.bars.size} bars in %.1f ms, seek to $target in %.1f ms".format(mapMs, seekMs))
                Native.render(h, buffer, frames, 0f)
                val samples = buffer.asFloatBuffer()
                assertTrue("silent target bar", (0 until 48000).any { abs(samples.get(it)) > 0.001f })
                // Check both sides of the boundary, allowing for the map's millisecond precision.
                for ((frame, index) in listOf(0L to target, (changeFrame - 480) to (change - 1), (changeFrame + 480) to change)) {
                    val now = Now()
                    assertTrue(Native.now(h, frame, now.v))
                    val bar = map.bars[index]
                    assertEquals(map.bars.size, now.pieceBars)
                    assertEquals(index, now.pieceBar)
                    assertEquals(bar.section, now.section)
                    assertEquals(bar.inSection, now.bar)
                    assertEquals(bar.bpm, now.bpm.toDouble(), 0.001)
                    assertEquals(bar.energy, now.energy, 0.0001f)
                    assertEquals(if (index < change) 1 else 2, now.cue)
                    assertEquals(saved.key, now.startKey)
                    assertEquals(29, now.revision)
                    assertEquals(generation, now.generation)
                    val heard = checkNotNull(recording.read(h, frame, now, 0))
                    assertTrue(saved.sameVersion(heard))
                    assertEquals(saved.startBpm, heard.startBpm, 0.0)
                }
            } finally {
                Native.destroy(h)
            }
        }
    }

    @Test
    fun chordChartsMatchRecordedMapsAcrossTheCatalog() {
        val recording = Recording(catalog)
        // Check the metre chosen automatically for every genre.
        for ((i, style) in catalog.styles.withIndex()) {
            val generation = 1 + i % CURRENT_GENERATION
            val opening = Tuning.of(style.id to 1)
            // A second tap on the only genre would empty the mix.
            val middle = opening.toggle(if (style.id == "jazzballad") "swing" else "jazzballad")
            val saved = Piece(
                8100L + i, 5, 0.5f, 0.5f, opening, startMode = i % 3, startBpm = 121.25,
                changes = listOf(TuningChange(4, middle), TuningChange(12, opening)), generation = generation,
            )
            val label = "${style.id}, generation $generation"
            val map = checkNotNull(recording.map(saved)) { label }
            val chart = checkNotNull(recording.chords(saved)) { label }
            assertEquals(label, map.bars.size, chart.bars.size)
            for ((bar, changes) in chart.bars.withIndex()) {
                assertEquals(label, 0f, changes.first().phase, 0f)
                for (cue in changes) {
                    assertTrue(label, cue.metre in listOf(3, 4, 6, 7))
                    assertEquals(label, cue, chart.at(bar, cue.phase))
                    val tones = cue.tones(english = true)
                    assertTrue(label, cue.name.startsWith(tones.first()))
                    if (cue.root != cue.bass) assertTrue(label, cue.name.substringAfterLast('/') in tones)
                }
            }
        }
    }

    @Test
    fun seekingToTheFinalChordKeepsTheTonicAfterAGenreChange() {
        val recording = Recording(catalog)
        val opening = Tuning.of("rock" to 1)
        val piece = Piece(1, 4, 0.5f, 0.5f, opening, startMode = 1).heard()
        val map = checkNotNull(recording.map(piece))
        val ending = map.bars.indexOfFirst { it.section == 'e' }
        assertTrue(ending > 0)
        val outro = Tuning.of("soul" to 1)
        val saved = piece.copy(changes = listOf(TuningChange(ending, outro)))
        val chart = checkNotNull(recording.chords(saved))
        val attack = map.bars.size - 2
        assertEquals(listOf(piece.key, piece.key), chart.bars.takeLast(2).map { it.single().root })
        val h = Native.create(context.assets, 48000, 13, 3, 170, true)
        try {
            recording.play(h, saved, 29, attack)
            Native.render(h, ByteBuffer.allocateDirect(4800 * 8).order(ByteOrder.nativeOrder()), 4800, 0f)
            val now = Now()
            assertTrue(Native.now(h, 0, now.v))
            assertEquals(attack, now.pieceBar)
            assertEquals(piece.key, now.key)
            assertEquals(chart.bars[attack].single().name, Native.chordAt(h, 0))
        } finally {
            Native.destroy(h)
        }
    }

    @Test
    fun chordAtChangesOnTheCorrectSampleAfterSeeking() {
        val recording = Recording(catalog)
        val rate = 48000
        for (generation in 1..CURRENT_GENERATION) {
            // Swing has turnarounds with two chords in a bar. Pick one without
            // overriding the composer's tempo, metre or harmonic rhythm.
            val opening = Tuning.of("swing" to 1)
            val later = Tuning.of("jazzballad" to 1)
            val label = "generation $generation"
            val (original, target) = (1L..8L).firstNotNullOfOrNull { seed ->
                val song = Piece(seed, 2, 0.5f, 0.5f, opening, startMode = 2, generation = generation)
                val bars = checkNotNull(recording.chords(song)).bars
                val bar = bars.indexOfFirst { it.size > 1 && it[0].name != it[1].name }
                if (bar >= 0 && bar + 2 < bars.size) song to bar else null
            } ?: error("No chord changes in $label")
            val change = target + 2
            val saved = original.copy(changes = listOf(TuningChange(change, later)))
            val map = checkNotNull(recording.map(saved)) { label }
            val chart = checkNotNull(recording.chords(saved)) { label }
            val cues = chart.bars[target]
            val beats = when (cues.first().metre) {
                4 -> 4.0
                7 -> 3.5
                else -> 3.0
            }
            // The first sample at or beyond the stored float phase belongs to the new chord.
            val length = beats * 60 / map.bars[target].bpm * rate
            val estimate = (length * cues[1].phase).toLong()
            val boundary = (estimate - 1..estimate + 2).first { (it / length).toFloat() >= cues[1].phase }
            val editFrame = (map.time(change) - map.time(target)) * 48
            val frames = editFrame.toInt() + 2400
            val buffer = ByteBuffer.allocateDirect(frames * 8).order(ByteOrder.nativeOrder())
            val h = Native.create(context.assets, rate, 13, 3, 170, true)
            try {
                recording.play(h, saved, 29, target)
                Native.render(h, buffer, frames, 0f)
                val samples = buffer.asFloatBuffer()
                assertTrue(label, (0 until samples.limit()).any { abs(samples.get(it)) > 0.001f })
                fun chord(frame: Long, bar: Int): String {
                    val now = Now()
                    assertTrue(label, Native.now(h, frame, now.v))
                    assertEquals(label, generation, now.generation)
                    assertEquals(label, bar, now.pieceBar)
                    assertEquals(label, if (bar < change) 0 else 1, now.cue)
                    val name = Native.chordAt(h, frame)
                    assertEquals(label, chart.at(bar, now.phase).name, name)
                    return name
                }
                assertEquals(label, cues[0].name, chord(0, target))
                assertEquals(label, cues[0].name, chord(boundary - 1, target))
                assertEquals(label, cues[1].name, chord(boundary, target))
                chord(editFrame - 480, change - 1)
                chord(editFrame + 480, change)
            } finally {
                Native.destroy(h)
            }
        }
    }

    @Test
    fun silentExportLeavesTheDestinationIntact() = runBlocking {
        val file = File.createTempFile("mix", ".m4a", context.cacheDir)
        try {
            file.writeText("previous file")
            val piano = Piece(42, 4, 0.5f, 0.5f, Tuning.of("piano" to 1))
            val map = checkNotNull(Recording(catalog).map(piano))
            val muted = MixPart.entries.fold(ListeningMix()) { mix, part -> mix.toggleMute(part) }
            val bassOnly = ListeningMix().toggleSolo(MixPart.Bass)
            assertTrue(map.audible(ListeningMix()))
            assertFalse(bassOnly.silent)
            assertFalse(map.audible(bassOnly))
            for (mix in listOf(muted, bassOnly)) {
                val error = runCatching { Export.save(context, catalog, piano, Uri.fromFile(file), mix) {} }.exceptionOrNull()
                assertTrue("expected silent export rejection, got $error", error is IllegalArgumentException)
                assertEquals("previous file", file.readText())
            }
        } finally {
            file.delete()
        }
    }

    @Test
    fun savesAWholePiece() {
        val quiet = MixPart.entries.fold(ListeningMix()) { mix, part -> mix.withLevel(part, 2) }
        checkExport(CURRENT_GENERATION, quiet)
    }

    @Test
    fun savesALegacyPiece() = checkExport(1)

    @Test
    fun savesAGenerationTwoPiece() = checkExport(2)

    @Test
    fun savesAGenerationThreePiece() = checkExport(3)

    @Test
    fun savesAGenerationFourPiece() = checkExport(4)

    @Test
    fun savesAGenerationFivePiece() = checkExport(5)

    @Test
    fun savesAGenerationSixPiece() = checkExport(6)

    @Test
    fun savesAGenerationSevenPiece() = checkExport(7)

    @Test
    fun savesAGenerationEightPiece() = checkExport(8)

    @Test
    fun savesAGenerationNinePiece() = checkExport(9)

    @Test
    fun savesAGenerationTenPiece() = checkExport(10)

    private fun checkExport(generation: Int, mix: ListeningMix = ListeningMix()) = runBlocking {
        val file = File(context.cacheDir, "piece-$generation.m4a").apply { createNewFile() }
        val piece = Piece(
            123456789, 4, 0.5f, 0.5f, Tuning.of("punk" to 1),
            changes = listOf(TuningChange(4, Tuning.of("rock" to 1))),
            generation = generation,
        )
        var last = 0f
        val from = SystemClock.elapsedRealtime()
        Export.save(context, catalog, piece, Uri.fromFile(file), mix) { last = it }
        val took = (SystemClock.elapsedRealtime() - from) / 1000.0
        val x = MediaExtractor().apply { setDataSource(file.path) }
        val f = x.getTrackFormat(0)
        val seconds = f.getLong(MediaFormat.KEY_DURATION) / 1e6
        Log.i("MusicTest", "export %.0f s of music in %.1f s, %d kB, progress %.2f".format(seconds, took, file.length() / 1024, last))
        assertEquals("audio/mp4a-latm", f.getString(MediaFormat.KEY_MIME))
        // Allow for padding at the AAC frame boundaries.
        val map = checkNotNull(Recording(catalog).map(piece))
        assertEquals("generation $generation export duration", map.durationMs / 1000.0, seconds, 0.25)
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
        // Check the decoded file itself. Ignoring the 2% mix would produce a full-volume export.
        if (mix.changed) assertTrue("quiet export peak $loud", loud in 10..5000)
        else assertTrue("loudest $loud", loud > 5000)
    }

    @Test
    fun nowTellsWhatIsHeard() {
        val t = Tuning.of("salsa" to 1)
        val h = Native.create(context.assets, 48000, 1, 3, 100, true)
        Native.set(h, catalog.indices(t), floatArrayOf(1f), FloatArray(0))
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
