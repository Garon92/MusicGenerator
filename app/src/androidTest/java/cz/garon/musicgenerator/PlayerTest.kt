package cz.garon.musicgenerator

import android.content.ComponentName
import android.media.AudioAttributes
import android.media.AudioFocusRequest
import android.media.AudioManager
import android.os.SystemClock
import android.util.Log
import androidx.media3.common.Player
import androidx.media3.session.MediaController
import androidx.media3.session.SessionToken
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.SleepTimer
import cz.garon.musicgenerator.model.BandPart
import cz.garon.musicgenerator.model.CURRENT_GENERATION
import cz.garon.musicgenerator.model.Inspiration
import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.MixPart
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.RadioMode
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith
import java.util.concurrent.TimeUnit
import kotlin.random.Random

/** The player as the system sees it: through the media session. */
@RunWith(AndroidJUnit4::class)
class PlayerTest {
    private val instrumentation = InstrumentationRegistry.getInstrumentation()
    private val context = instrumentation.targetContext
    private lateinit var playback: Playback
    private lateinit var controller: MediaController

    private fun <T> main(f: () -> T): T {
        var r: Result<T>? = null
        instrumentation.runOnMainSync { r = runCatching(f) }
        return r!!.getOrThrow()
    }

    private fun until(what: String, seconds: Int = 15, f: () -> Boolean) {
        val end = SystemClock.elapsedRealtime() + seconds * 1000
        while (!main(f)) {
            if (SystemClock.elapsedRealtime() / 50 % 10 == 0L) log(what)
            assertTrue("never happened: $what", SystemClock.elapsedRealtime() < end)
            SystemClock.sleep(50)
        }
    }

    private fun log(what: String) = main {
        val n = Now().also { playback.now(it) }
        Log.i("MusicTest", "%-10s %s seed %x piece %d bar %d of %d phase %.2f bpm %.0f busy %s ready %s under %d".format(what, playback.phase.value, playback.piece.value?.seed ?: 0, n.piece, n.pieceBar, n.pieceBars, n.phase, n.bpm, playback.busy(), controller.isPlaying, playback.underruns))
    }

    private fun heard(): Now = main { Now().also { playback.now(it) } }

    @Before
    fun connect() {
        playback = main { Playback.get(context) }
        val future = main { MediaController.Builder(context, SessionToken(context, ComponentName(context, PlayerService::class.java))).buildAsync() }
        controller = future.get(20, TimeUnit.SECONDS)
    }

    @After
    fun leave() = main {
        playback.stop()
        controller.release()
    }

    @Test
    fun playsPausesAndGoesOn() {
        main { controller.play() }
        until("music plays") { controller.isPlaying && playback.phase.value == Phase.Playing && playback.piece.value != null }
        val a = heard()
        log("a")
        repeat(6) { SystemClock.sleep(500); log("b") }
        val b = heard()
        assertTrue(a.pieceBar + a.phase < b.pieceBar + b.phase || a.piece != b.piece)
        val title = main { controller.mediaMetadata.title.toString() }
        assertTrue(title, title.length > 4)
        assertTrue(main { controller.mediaMetadata.artworkData!!.size } > 5000)
        main { controller.pause() }
        until("music is quiet") { !controller.isPlaying && playback.phase.value == Phase.Paused }
        SystemClock.sleep(600)
        val c = heard()
        SystemClock.sleep(1000)
        val d = heard()
        assertEquals(c.pieceBar + c.phase, d.pieceBar + d.phase, 0.01f)
        main { controller.play() }
        until("music goes on") { controller.isPlaying }
        SystemClock.sleep(1000)
        assertEquals("the same piece goes on", title, main { controller.mediaMetadata.title.toString() })
    }

    /** Older Androids start a paused track again only when its buffer is completely full. */
    @Test
    fun goesOnAfterEveryPause() {
        fun exercise(looking: Boolean, mixing: Boolean) {
            main {
                playback.looking(looking)
                playback.mixing(mixing)
            }
            main { controller.play() }
            until("music plays") { controller.isPlaying }
            repeat(6) { k ->
                SystemClock.sleep(700L + 130 * k)
                main { controller.pause() }
                until("quiet") { !controller.isPlaying }
                SystemClock.sleep(250)
                val a = heard()
                main { controller.play() }
                until("plays again") { controller.isPlaying }
                SystemClock.sleep(900)
                val b = heard()
                val before = a.pieceBar + a.phase
                val after = b.pieceBar + b.phase
                assertTrue(
                    "stands still after pause $k, looking $looking, mixing $mixing, position $before -> $after, underruns ${playback.underruns}",
                    a.piece != b.piece || after > before + 0.1f,
                )
            }
        }
        try {
            exercise(looking = true, mixing = false)
            exercise(looking = true, mixing = true)
            exercise(looking = false, mixing = true)
        } finally {
            main {
                playback.mixing(false)
                playback.looking(true)
            }
        }
    }

    /** Playback survives between tests. Start a new piece with short, predictable bars. */
    private fun freshPiece(): Piece {
        main {
            playback.looking(true)
            controller.play()
        }
        until("music plays") { playback.piece.value != null && controller.isPlaying }
        val tuning = Tuning.of("techno" to 1).copy(bpm = 180, metre = 4, morph = 2)
        val before = main {
            val number = playback.number.value
            playback.tune(tuning)
            playback.next()
            number
        }
        until("fresh piece", 20) {
            val p = playback.piece.value
            playback.number.value > before && p != null && p.tuning == tuning && p.changes.isEmpty() && !playback.busy()
        }
        return main { playback.piece.value!! }
    }

    @Test
    fun bassLockedWhilePausedIsRecordedOnResumeAndCanReturnToAuto() {
        val initial = freshPiece()
        val locked = initial.tuning.withPart(BandPart.Bass, "funk")
        val auto = locked.withPart(BandPart.Bass, null)
        val techno = playback.catalog.index("techno")
        val funk = playback.catalog.index("funk")
        val now = Now()
        assertTrue(!locked.has("funk") && funk >= 0 && techno >= 0)
        main { controller.pause() }
        // The speaker fades out briefly after the session reports Paused.
        var position = -1f
        until("speaker stops moving") {
            if (controller.isPlaying || playback.phase.value != Phase.Paused || !playback.now(now)) return@until false
            val previous = position
            position = now.pieceBar + now.phase
            position == previous
        }
        main { playback.tune(locked) }
        // Stay paused through the slider debounce, with the old score still at the speaker.
        val checkUntil = SystemClock.elapsedRealtime() + 250
        until("bass selection stays silent") {
            assertTrue(!controller.isPlaying && playback.phase.value == Phase.Paused)
            assertTrue(playback.now(now))
            assertEquals(position, now.pieceBar + now.phase, 0f)
            assertEquals(techno, now.assigned(4))
            assertEquals(locked, playback.library.tuning.value)
            assertEquals(initial, playback.piece.value)
            SystemClock.elapsedRealtime() >= checkUntil
        }
        main { controller.play() }
        until("funk bass reaches the speaker and the recording") {
            controller.isPlaying && playback.now(now) && now.assigned(4) == funk && now.cue == 1 &&
                playback.audible.value == locked && playback.piece.value?.changes?.singleOrNull()?.tuning == locked
        }
        main {
            playback.tune(auto)
            playback.tune(locked)
            playback.tune(auto)
        }
        until("Auto restores the bass from the mix") {
            controller.isPlaying && playback.now(now) && now.assigned(4) == techno && now.cue == 2 &&
                playback.audible.value == initial.tuning && playback.piece.value?.changes?.lastOrNull()?.tuning == initial.tuning
        }
        val recorded = main { playback.piece.value!! }
        assertEquals(initial.seed, recorded.seed)
        assertEquals(initial.tuning, recorded.tuning)
        assertEquals(listOf(locked, initial.tuning), recorded.changes.map { it.tuning })
    }

    @Test
    fun nextAndPrevious() {
        val first = freshPiece().seed
        main { controller.seekToNext() }
        until("second piece", 20) { playback.piece.value!!.seed != first && controller.hasNextMediaItem() }
        val second = main { playback.piece.value!!.seed }
        main { controller.seekToNext() }
        until("third piece", 20) { playback.piece.value!!.seed != second }
        assertNotEquals(first, main { playback.piece.value!!.seed })
        main { controller.seekToPrevious() }
        until("second piece again", 20) { playback.piece.value!!.seed == second && controller.hasPreviousMediaItem() }
        main { controller.seekToPrevious() }
        until("the first piece again", 20) { playback.piece.value!!.seed == first }
    }

    @Test
    fun replayKeepsTheTimelineAndFollowsItsChanges() {
        val initial = freshPiece()
        assertTrue(main { playback.favourite() })
        assertTrue(main { playback.library.isFavourite(initial) })
        val now = Now()
        // Leave time to observe the initial tuning on replay, even on a slow device.
        until("first bar completed") { playback.now(now) && now.pieceBar >= 1 }
        val changed = initial.tuning.copy(bpm = 162, mood = 2)
        main { playback.tune(changed) }
        until("change reaches the speaker") {
            playback.audible.value == changed && playback.piece.value?.changes?.lastOrNull()?.tuning == changed
        }
        val saved = main { playback.piece.value!! }
        assertTrue(main { playback.favourite() })
        assertTrue(main { playback.library.isFavourite(initial) && playback.library.isFavourite(saved) })
        assertEquals(initial.seed, saved.seed)
        assertEquals(initial.tuning, saved.tuning)
        val bar = saved.changes.single().bar
        assertTrue("change starts after the opening", bar > 0)
        assertTrue("change is audible", heard().pieceBar >= bar)

        // Replaying the same seed must still produce a new playback instance.
        val before = main {
            val number = playback.number.value
            playback.replay(saved)
            number
        }
        until("replay starts with the original tuning", 20) {
            playback.number.value > before && playback.piece.value?.seed == saved.seed &&
                playback.audible.value == initial.tuning && playback.library.tuning.value == initial.tuning &&
                playback.now(now) && now.cue == 0 && now.pieceBar < bar
        }
        assertEquals(saved.changes, main { playback.piece.value!!.changes })
        until("replay reaches the recorded change") {
            playback.now(now) && now.cue == 1 && now.pieceBar >= bar &&
                playback.audible.value == changed && playback.library.tuning.value == changed
        }
        val replayed = main { playback.piece.value!! }
        assertTrue(saved.sameVersion(replayed))
        main {
            playback.favourite()
            assertTrue(playback.library.isFavourite(initial))
            assertTrue(!playback.library.isFavourite(saved))
            playback.library.toggleFavourite(initial)
        }
    }

    @Test
    fun seekingWithinAFavouriteKeepsTheTimerAndEditingLeavesTheOriginalIntact() {
        val initial = freshPiece()
        val middle = initial.tuning.copy(bpm = 174, mood = 2)
        val later = middle.copy(bpm = 162, mood = 4)
        val saved = initial.copy(changes = listOf(
            TuningChange(4, middle), TuningChange(12, later), TuningChange(24, initial.tuning),
        ))
        main { playback.replay(saved) }
        until("recording starts", 20) { controller.isPlaying && playback.piece.value?.sameVersion(saved) == true }
        assertTrue(main { playback.favourite() })
        try {
            val now = Now()
            val before = main {
                playback.sleep(SleepTimer.EndOfPiece)
                playback.number.value
            }
            val start = SystemClock.elapsedRealtime()
            val requestMs = main {
                val from = SystemClock.elapsedRealtimeNanos()
                playback.replay(saved, 9)
                (SystemClock.elapsedRealtimeNanos() - from) / 1e6
            }
            until("seek reaches the speaker", 20) {
                controller.isPlaying && playback.number.value > before && playback.now(now) && now.pieceBar in 9..11 && now.cue == 1 &&
                    playback.audible.value == middle && playback.library.tuning.value == middle
            }
            val elapsed = SystemClock.elapsedRealtime() - start
            Log.i("MusicTest", "playing seek, main thread %.1f ms, heard after $elapsed ms".format(requestMs))
            assertTrue(main { playback.piece.value?.sameVersion(saved) == true })
            assertEquals(SleepTimer.EndOfPiece, main { playback.timer.value })
            until("next recorded change after seek") {
                playback.now(now) && now.pieceBar >= 12 && now.cue == 2 &&
                    playback.audible.value == later && playback.library.tuning.value == later
            }

            val manual = later.copy(mood = 3)
            main { playback.tune(manual) }
            until("manual change replaces the future cue") {
                playback.audible.value == manual && playback.piece.value?.changes?.lastOrNull()?.tuning == manual
            }
            val edited = main { playback.piece.value!! }
            assertEquals(saved.seed, edited.seed)
            assertEquals(saved.changes.take(2), edited.changes.dropLast(1))
            assertTrue(edited.changes.last().bar in 13..23)
            assertTrue(main { playback.library.isFavourite(saved) && !playback.library.isFavourite(edited) })
            assertEquals(SleepTimer.EndOfPiece, main { playback.timer.value })
            main { playback.next() }
            until("timer stops at a different piece", 20) {
                playback.piece.value?.seed != saved.seed && playback.timer.value == null &&
                    playback.phase.value == Phase.Paused && !controller.isPlaying
            }
        } finally {
            main {
                playback.sleep(null)
                if (playback.library.isFavourite(saved)) playback.library.toggleFavourite(saved)
            }
        }
    }

    @Test
    fun lastSeekWinsAndPauseSurvivesItsPreparation() {
        val original = freshPiece()
        val middle = original.tuning.copy(mood = 2)
        val edited = middle.copy(bpm = 164)
        val target = original.copy(changes = listOf(TuningChange(4, middle), TuningChange(20, original.tuning)))
        main {
            playback.pause()
            playback.replay(original, 50)
            playback.replay(target, 10)
            playback.tune(edited)
            playback.pause()
        }
        SystemClock.sleep(600)
        assertEquals(Phase.Paused, main { playback.phase.value })
        main { playback.play() }
        val now = Now()
        until("last requested bar", 20) {
            playback.now(now) && now.pieceBar == 10 && playback.audible.value == middle
        }
        until("edit belongs to the new position") {
            playback.audible.value == edited && playback.library.tuning.value == edited
        }
        val played = main { playback.piece.value!! }
        assertEquals(original.seed, played.seed)
        assertEquals(listOf(TuningChange(4, middle), TuningChange(11, edited)), played.changes)
    }

    @Test
    fun backgroundRadioPlaysItsPreviewAndRecordsEachChangeAtTheSpeaker() {
        val initial = freshPiece()
        val first = main {
            playback.looking(false)
            playback.sleep(SleepTimer.EndOfPiece)
            playback.startRadio(RadioMode.Explore, 8)
            playback.radio.value!!
        }
        try {
            assertEquals(initial.tuning, first.home)
            assertTrue(main { playback.piece.value!!.changes.isEmpty() })
            assertTrue(main { !playback.busy() })
            main { playback.pause() }
            until("radio paused") { !controller.isPlaying }
            SystemClock.sleep(500)
            val left = main { playback.radioLeft() }
            SystemClock.sleep(1600)
            assertEquals(left, main { playback.radioLeft() })
            main { playback.play() }
            until("first automatic transition in the background", 25) {
                playback.radio.value?.steps == 1 && playback.audible.value == first.upcoming[0] &&
                    playback.library.tuning.value == first.upcoming[0]
            }
            val a = main { playback.piece.value!! }
            assertEquals(initial.seed, a.seed)
            assertEquals(first.upcoming.first(), a.changes.single().tuning)
            assertTrue(a.changes.single().bar in 8..12)
            assertEquals(first.upcoming[1], main { playback.radio.value!!.upcoming.first() })
            main {
                val planned = playback.radio.value!!.upcoming
                playback.startRadio(RadioMode.Explore, 32)
                assertEquals(planned, playback.radio.value!!.upcoming)
                assertTrue(playback.radioLeft() >= 32)
            }
            main { playback.advanceRadio() }
            until("next preview plays early", 15) {
                playback.radio.value?.steps == 2 && playback.audible.value == first.upcoming[1]
            }
            val saved = main { playback.piece.value!! }
            assertEquals(first.upcoming.take(2), saved.changes.map { it.tuning })
            assertTrue(saved.changes[1].bar - saved.changes[0].bar in 1..7)
            assertEquals(SleepTimer.EndOfPiece, main { playback.timer.value })
            main {
                playback.stopRadio(restore = true)
                assertEquals(first.home, playback.library.tuning.value)
                assertEquals(-1, playback.radioLeft())
            }
            until("home mix reaches the speaker") { playback.audible.value == initial.tuning }
            main {
                playback.sleep(null)
                playback.startRadio(RadioMode.Nearby, 16)
                playback.replay(saved, saved.changes.last().bar)
                assertEquals(null, playback.radio.value)
            }
            until("recording of the radio can be replayed") {
                playback.piece.value?.sameVersion(saved) == true && playback.audible.value == first.upcoming[1]
            }
        } finally {
            main { playback.sleep(null); playback.looking(true) }
        }
    }

    @Test
    fun listeningMixLeavesRadioAndTheRecordedTimelineAlone() {
        val original = main { playback.mix.value }
        val first = freshPiece()
        val mix = ListeningMix().withLevel(MixPart.Bass, 73).toggleMute(MixPart.Lead).toggleSolo(MixPart.Drums)
        try {
            val radio = main {
                playback.startRadio(RadioMode.Explore, 64)
                val session = checkNotNull(playback.radio.value)
                playback.setMix(mix)
                assertEquals(mix, playback.mix.value)
                session
            }
            val start = heard()
            val now = Now()
            until("mix reaches the speaker") {
                playback.now(now) && now.pieceBar >= start.pieceBar + 2
            }
            main {
                assertEquals(start.revision, now.revision)
                assertEquals(first, playback.piece.value)
                assertEquals(first, playback.library.history.value.first())
                assertEquals(first.tuning, playback.library.tuning.value)
                assertEquals(first.tuning, playback.audible.value)
                assertEquals(radio, playback.radio.value)
                playback.advanceRadio()
            }
            until("radio changes the music under the mix") {
                playback.radio.value?.steps == 1 && playback.audible.value == radio.upcoming.first()
            }
            main {
                val recorded = checkNotNull(playback.piece.value)
                assertEquals(first.seed, recorded.seed)
                assertEquals(radio.upcoming.first(), recorded.changes.single().tuning)
                assertEquals(mix, playback.mix.value)
                playback.setMix(ListeningMix())
                assertEquals(recorded, playback.piece.value)
                assertEquals(1, playback.radio.value?.steps)
            }
        } finally {
            main {
                playback.setMix(original)
                playback.stopRadio(restore = true)
            }
        }
    }

    @Test
    fun radioFollowsSkipsAndGivesWayToManualEdits() {
        val home = freshPiece()
        val next = main {
            playback.startRadio(RadioMode.Focus, 32)
            playback.next()
            playback.radio.value!!.upcoming.first()
        }
        until("radio stays on after skip") {
            playback.piece.value?.seed != home.seed && playback.radio.value?.steps == 0 && playback.radioLeft() > 0
        }
        main { playback.advanceRadio() }
        until("focused music") { playback.audible.value == next && playback.radio.value?.steps == 1 }
        main {
            playback.stopRadio(restore = false)
            assertEquals(next, playback.library.tuning.value)
            playback.startRadio(RadioMode.Explore, 16)
            playback.tune(next.copy(bpm = 172))
            assertEquals(null, playback.radio.value)
            assertEquals(-1, playback.radioLeft())
        }
        until("manual edit replaces radio") { playback.audible.value == next.copy(bpm = 172) }
    }

    @Test
    fun editingALegacyReplayKeepsItsGenerationUntilSkip() = checkEditedReplay(1)

    @Test
    fun editingGenerationTwoKeepsItsComposerUntilSkip() = checkEditedReplay(2)

    @Test
    fun editingGenerationThreeKeepsItsComposerUntilSkip() = checkEditedReplay(3)

    @Test
    fun editingGenerationFourKeepsItsComposerUntilSkip() = checkEditedReplay(4)

    @Test
    fun editingGenerationFiveKeepsItsComposerUntilSkip() = checkEditedReplay(5)

    @Test
    fun editingGenerationSixKeepsItsComposerUntilSkip() = checkEditedReplay(6)

    @Test
    fun editingGenerationSevenKeepsItsComposerUntilSkip() = checkEditedReplay(7)

    @Test
    fun editingGenerationEightKeepsItsComposerUntilSkip() = checkEditedReplay(8)

    @Test
    fun editingTheCurrentGenerationKeepsItsComposerUntilSkip() = checkEditedReplay(CURRENT_GENERATION)

    private fun checkEditedReplay(generation: Int) {
        val current = freshPiece()
        assertEquals(CURRENT_GENERATION, current.generation)
        val saved = current.copy(generation = generation)
        val now = Now()
        val before = main {
            val number = playback.number.value
            playback.replay(saved)
            number
        }
        until("generation $generation replay reaches the speaker", 20) {
            playback.number.value > before && playback.now(now) && now.generation == generation &&
                playback.piece.value?.sameVersion(saved) == true
        }
        val target = saved.tuning.copy(mood = 3)
        main { playback.tune(target) }
        until("live edit recorded on generation $generation") {
            playback.audible.value == target && playback.piece.value?.changes?.singleOrNull()?.tuning == target
        }
        val edited = main { playback.piece.value!! }
        assertEquals(saved.seed, edited.seed)
        assertEquals(generation, edited.generation)
        assertEquals(generation, heard().generation)
        main {
            assertTrue(playback.library.history.value.first().sameVersion(edited))
            assertTrue(playback.favourite())
            for (other in 1..CURRENT_GENERATION) {
                assertEquals(other == generation, playback.library.isFavourite(edited.copy(generation = other)))
            }
            playback.library.toggleFavourite(edited)
            playback.next()
        }
        until("next piece uses the current composer", 20) {
            val next = playback.piece.value
            next != null && next.seed != saved.seed && next.generation == CURRENT_GENERATION &&
                next.tuning == target && next.changes.isEmpty() && playback.now(now) && now.generation == CURRENT_GENERATION
        }
    }

    @Test
    fun stepsAsideForACall() {
        main { controller.play() }
        until("music plays") { controller.isPlaying }
        val audio = context.getSystemService(AudioManager::class.java)
        val call = AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN_TRANSIENT).setOnAudioFocusChangeListener { }
            .setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_VOICE_COMMUNICATION).build()).build()
        assertEquals(AudioManager.AUDIOFOCUS_REQUEST_GRANTED, audio.requestAudioFocus(call))
        until("quiet during the call") { playback.phase.value == Phase.Interrupted && !controller.isPlaying && controller.playWhenReady }
        audio.abandonAudioFocusRequest(call)
        until("goes on after the call") { playback.phase.value == Phase.Playing && controller.isPlaying }

        val other = AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN).setOnAudioFocusChangeListener { }.build()
        audio.requestAudioFocus(other)
        until("another player wins") { playback.phase.value == Phase.Paused }
        audio.abandonAudioFocusRequest(other)
        SystemClock.sleep(500)
        assertEquals(Phase.Paused, main { playback.phase.value })
    }

    @Test
    fun sleepTimerTurnsItOff() {
        main { controller.play() }
        until("music plays") { controller.isPlaying }
        main { playback.sleep(SleepTimer.At(SystemClock.elapsedRealtime() + 4000)) }
        until("fell asleep") { playback.phase.value == Phase.Paused && playback.timer.value == null }
        main { controller.play() }
        until("wakes up loud") { controller.isPlaying }
    }

    @Test
    fun stopLetsGo() {
        main { controller.play() }
        until("music plays") { controller.isPlaying }
        main { controller.stop() }
        until("stopped") { playback.phase.value == Phase.Stopped && controller.playbackState == Player.STATE_IDLE }
        main {
            controller.prepare()
            controller.play()
        }
        until("starts again") { controller.isPlaying }
    }

    @Test
    fun manyChangesNoDropouts() {
        main { controller.play() }
        until("music plays") { controller.isPlaying }
        SystemClock.sleep(1000)
        val before = playback.underruns
        val restarts = playback.restarts
        val seed = SystemClock.elapsedRealtime().toInt()
        Log.i("MusicTest", "changes from seed $seed")
        val r = Random(seed)
        var stuck = 0
        val styles = main { playback.catalog.styles.map { it.id } }
        repeat(30) {
            main {
                var t: Tuning = Inspiration.next(styles, playback.library.tuning.value, r)
                if (r.nextInt(3) == 0) t = t.copy(bpm = 60 + r.nextInt(130))
                playback.tune(t)
                if (r.nextInt(6) == 0) playback.next()
            }
            val a = heard()
            SystemClock.sleep(900L + r.nextInt(700))
            val b = heard()
            assertTrue(main { playback.phase.value.wanted })
            if (a.piece == b.piece && a.pieceBar + a.phase >= b.pieceBar + b.phase) {
                stuck++
                log("stuck")
            }
        }
        assertEquals("the music stood still", 0, stuck)
        Log.i("MusicTest", "underruns ${playback.underruns - before}, load ${playback.load}, restarts ${playback.restarts - restarts}")
        assertEquals("the output was lost", restarts, playback.restarts)
        assertNotEquals(0f, playback.load)
    }
}
