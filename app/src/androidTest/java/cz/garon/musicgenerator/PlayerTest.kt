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
import cz.garon.musicgenerator.engine.Recording
import cz.garon.musicgenerator.engine.SleepTimer
import cz.garon.musicgenerator.model.CURRENT_GENERATION
import cz.garon.musicgenerator.model.Inspiration
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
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
        // A new installation waits in silence for the first choice.
        main { if (playback.library.tuning.value.empty) playback.selectGenres(Tuning.of("synthwave" to 60, "deephouse" to 40), sound = false) }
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
        fun exercise(looking: Boolean) {
            main {
                playback.looking(looking)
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
                    "stands still after pause $k, looking $looking, position $before -> $after, underruns ${playback.underruns}",
                    a.piece != b.piece || after > before + 0.1f,
                )
            }
        }
        try {
            exercise(looking = true)
            exercise(looking = false)
        } finally {
            main {
                playback.looking(true)
            }
        }
    }

    private val duo = Tuning.of("techno" to 50, "house" to 50)

    /** Playback survives between tests. Start a new piece with short, predictable bars. */
    private fun freshPiece(tuning: Tuning = Tuning.of("techno" to 1)): Piece {
        main {
            playback.looking(true)
            controller.play()
        }
        until("music plays") { playback.piece.value != null && controller.isPlaying }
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
    fun discreteMixChangesReachTheSpeakerPromptlyAndLastSelectionWins() {
        freshPiece()
        val pair = Tuning.of("house" to 55, "dnb" to 45)
        val trio = Tuning.of("house" to 40, "dnb" to 30, "piano" to 30)

        fun select(target: Tuning, warm: Boolean, superseded: Tuning? = null) {
            val before = Now()
            val now = Now()
            val expected = playback.catalog.indices(target).toSet()
            val label = "${if (warm) "warm" else "first"} ${target.mix.size}-style selection"
            val (oldSeed, start) = main {
                assertTrue(controller.isPlaying && playback.now(before))
                val seed = playback.piece.value!!.seed
                val from = SystemClock.elapsedRealtime()
                if (superseded != null) playback.selectGenres(superseded)
                playback.selectGenres(target)
                seed to from
            }
            // The picker updates immediately. Measure the score at the output
            // frame, including the time spent waiting for the speaker buffer.
            until(label, 10) {
                val piece = playback.piece.value
                controller.isPlaying && piece != null && piece.seed != oldSeed &&
                    piece.tuning == target && piece.changes.isEmpty() && playback.audible.value == target &&
                    playback.now(now) && now.piece != before.piece && now.revision != before.revision &&
                    now.cue == 0 && now.morph == 1f
            }
            val elapsed = SystemClock.elapsedRealtime() - start
            Log.i("MusicTest", "$label heard after $elapsed ms, bar ${now.pieceBar}, previous bar ${before.barSeconds} s")
            val limit = if (warm) 4_000L else 10_000L
            assertTrue("$label took $elapsed ms", elapsed < limit)
            val cast = now.cast.filter { it >= 0 }
            assertEquals("everybody plays", expected, cast.toSet())
            val chairs = (0 until Now.ROLES).map(now::assigned).filter { it >= 0 }
            assertTrue("$chairs", cast[0] in chairs && cast.containsAll(chairs))
            main { assertEquals(cast, playback.cast.value!!.players.map { it.index }) }
            assertEquals(target, main { playback.library.tuning.value })
        }

        select(pair, warm = false)
        select(trio, warm = false)
        select(pair, warm = true)
        select(trio, warm = true, superseded = Tuning.of("techno" to 1, "trance" to 1))
        // A superseded edit must not take over on the next bar.
        val selected = heard()
        until("next bar of the chosen trio", 6) {
            val now = Now()
            playback.now(now) && now.piece == selected.piece && now.pieceBar > selected.pieceBar &&
                now.revision == selected.revision && now.cue == 0 && playback.audible.value == trio
        }
    }

    @Test
    fun singleGenreWhilePausedStartsAFreshPieceOnResume() {
        val initial = freshPiece()
        main { controller.pause() }
        until("paused") { playback.phase.value == Phase.Paused && !controller.isPlaying }
        val dnb = Tuning.of("dnb" to 1)
        main {
            playback.selectGenres(dnb, sound = false)
            assertEquals(Phase.Paused, playback.phase.value)
            assertEquals(dnb, playback.library.tuning.value)
            controller.play()
        }
        until("a new drum and bass piece", 20) {
            val piece = playback.piece.value
            controller.isPlaying && piece != null && piece.seed != initial.seed &&
                piece.tuning == dnb && piece.changes.isEmpty() && playback.audible.value == dnb
        }
        assertEquals(playback.catalog.index("dnb"), heard().assigned(Now.KICK))
    }

    /** Choosing a genre is a wish to hear it. Tidying up in a pause is not, and every change can be taken back. */
    @Test
    fun choosingPlaysAndRegretBringsTheSamePieceBack() {
        val piece = freshPiece()
        val alone = piece.tuning
        until("a few bars pass", 30) { heardBar() >= 2 && playback.piece.value?.seed == piece.seed }
        val back = main { playback.returning() }
        main { playback.toggleGenre("house") }
        assertEquals("whoever was added writes the piece", listOf("house", alone.mix.single().style), main { playback.cast.value?.players?.map { it.id } })
        until("a new piece with house", 25) { controller.isPlaying && playback.piece.value?.tuning == alone.toggle("house") }
        assertEquals(playback.catalog.index("house"), heard().cast[0])
        main(back)
        until("the old piece returns", 25) { controller.isPlaying && playback.piece.value?.seed == piece.seed }
        assertTrue("it starts over", heard().pieceBar >= 2)
        assertEquals(alone, main { playback.library.tuning.value })

        main { controller.pause() }
        until("quiet") { !controller.isPlaying }
        main { playback.toggleGenre("house") }
        until("adding in a pause plays", 25) { controller.isPlaying && playback.piece.value?.tuning == alone.toggle("house") }
        main { controller.pause() }
        until("quiet again") { !controller.isPlaying }
        main { playback.toggleGenre("house") }
        SystemClock.sleep(1500)
        assertFalse("taking away in a pause plays", main { controller.isPlaying || playback.phase.value.wanted })
        assertEquals(alone, main { playback.library.tuning.value })
    }

    /** The duo with this [share] for the genre that has written the piece, the rest is for the other one. */
    private fun author(share: Float): Tuning {
        val writer = main { playback.cast.value!!.players.first().id }
        return duo.divided(0, if (duo.mix[0].style == writer) share else 1 - share)
    }

    /** A finger on the divide: the piece goes on with the same band, also when the other genre has got a little more. */
    @Test
    fun otherSharesLetThePieceGoOn() {
        val piece = freshPiece(duo)
        val cast = main { playback.cast.value!! }
        assertEquals(cast.players.map { it.index }, heard().cast.filter { it >= 0 })
        until("a bar passes") { heardBar() >= 1 }
        for ((n, wish) in listOf(author(0.75f), author(0.45f)).withIndex()) {
            main {
                for (share in listOf(0.55f, 0.6f)) playback.drag(duo.divided(0, share))
                playback.drag(wish)
                playback.settle()
            }
            until("the shares reach the piece") { playback.audible.value == wish && playback.piece.value?.changes?.getOrNull(n)?.tuning == wish }
            assertEquals(piece.seed, main { playback.piece.value!!.seed })
            assertEquals(cast, main { playback.cast.value })
            assertEquals(cast.players.map { it.index }, heard().cast.filter { it >= 0 })
        }
    }

    /** Tempo, chords and form belong to the one who has written the piece. Whoever gets clearly more than he has starts a piece of his own. */
    @Test
    fun aGenreThatOvertakesStartsItsOwnPiece() {
        val piece = freshPiece(duo)
        val cast = main { playback.cast.value!! }
        until("a bar passes") { heardBar() >= 1 }
        val wish = author(0.3f)
        main { playback.tune(wish) }
        until("a piece of the other genre", 25) { controller.isPlaying && playback.piece.value?.let { it.seed != piece.seed && it.tuning == wish && it.changes.isEmpty() } == true }
        assertEquals(cast.players.reversed(), main { playback.cast.value!!.players })
        assertEquals(cast.players.last().index, heard().cast[0])
        assertEquals(wish, main { playback.library.tuning.value })
        main { controller.seekToPrevious() }
        until("the piece before returns", 25) { playback.piece.value?.seed == piece.seed }
    }

    /** A finger that rests is heard before it leaves, and the divide stays under it. */
    @Test
    fun aRestingFingerIsHeard() {
        val piece = freshPiece(duo)
        until("a bar passes") { heardBar() >= 1 }
        val rest = author(0.8f)
        val end = author(0.45f)
        main { for (t in listOf(duo.divided(0, 0.65f), rest)) playback.drag(t) }
        until("the shares under the finger reach the piece") { playback.audible.value == rest && playback.piece.value?.changes?.singleOrNull()?.tuning == rest }
        main {
            playback.drag(end)
            assertEquals(end, playback.library.tuning.value)
            playback.settle()
        }
        until("the last shares reach the piece") { playback.audible.value == end && playback.piece.value?.changes?.getOrNull(1)?.tuning == end }
        // There and back again changes nothing.
        main { for (t in listOf(rest, end)) playback.drag(t); playback.settle() }
        SystemClock.sleep(2500)
        assertEquals(listOf(rest, end), main { playback.piece.value!!.changes.map { it.tuning } })
        assertEquals(piece.seed, main { playback.piece.value!!.seed })
    }

    /** The ring gets every note at the moment when it leaves the speaker. */
    @Test
    fun theRingHearsTheNotes() {
        freshPiece(duo)
        val out = FloatArray(5 * 64)
        var last = main { playback.heard() }
        var notes = 0
        val kinds = mutableSetOf<Int>()
        until("a few bars of notes") {
            val now = playback.heard()
            val n = playback.struck(last, now, out)
            for (i in 0 until n) {
                val (age, kind, key, strength, who) = out.sliceArray(5 * i until 5 * i + 5)
                assertTrue("a note $age s old", age >= 0 && age <= (now - last) / playback.rate.toFloat() + 0.001f)
                assertTrue(kind.toInt() in 0..5 && key in 0f..127f && strength > 0 && strength <= 1 && (who == 0f || who == 1f))
                kinds += kind.toInt()
            }
            assertEquals("the same notes come again", 0, playback.struck(now, now, out))
            notes += n
            last = now
            notes > 40
        }
        assertTrue("only $kinds", kinds.size > 2)
    }

    private fun heardBar() = Now().also { playback.now(it) }.pieceBar

    /** All the genres can go. The music then waits in silence and starts with the first one that comes. */
    @Test
    fun withoutGenresTheMusicFallsSilentAndStartsWithTheNextOne() {
        val last = freshPiece()
        repeat(2) { round ->
            main { playback.library.tuning.value.mix.forEach { playback.toggleGenre(it.style) } }
            until("silence") { !controller.isPlaying && playback.phase.value == Phase.Paused }
            SystemClock.sleep(700)
            main {
                assertTrue(playback.library.tuning.value.empty)
                assertEquals(null, playback.piece.value)
                assertFalse(playback.favourite())
            }
            // The first tap may come before the rest of the old piece is forgotten.
            val dub = Tuning.of("dub" to 1)
            val asked = SystemClock.elapsedRealtime()
            main { playback.toggleGenre("dub") }
            until("dub right away", 20) {
                val piece = playback.piece.value
                assertTrue("the old piece came back", piece == null || piece.tuning == dub)
                controller.isPlaying && piece?.tuning == dub && playback.audible.value == dub
            }
            Log.i("MusicTest", "silence to music, round $round: ${SystemClock.elapsedRealtime() - asked} ms")
            assertEquals(0, heard().pieceBar)
            assertEquals(playback.catalog.index("dub"), heard().assigned(4))
        }
        main { playback.selectGenres(Tuning.EMPTY) }
        until("silence again") { !controller.isPlaying }
        main { playback.previous() }
        until("the last piece returns with its mix", 20) { controller.isPlaying && playback.piece.value?.tuning == playback.library.tuning.value }
        main { playback.selectGenres(Tuning.EMPTY) }
        // Play has nothing to play, so it rolls the dice.
        main { controller.play() }
        until("the dice chose", 25) { controller.isPlaying && !playback.library.tuning.value.empty && playback.piece.value != null }
        assertNotEquals(last.seed, main { playback.piece.value!!.seed })
    }

    @Test
    fun removingTheWaltzFromAMixStartsTechnoInFour() {
        val recording = Recording(playback.catalog)
        val classical = Tuning.of("classical" to 1)
        val waltz = (1L..40L).asSequence().map { Piece(it, 4, 0.5f, 0.5f, classical) }
            .first { recording.chords(it)?.at(0, 0f)?.metre == 3 }
        val now = Now()
        main { playback.replay(waltz) }
        until("classical piece in three", 20) {
            playback.piece.value?.seed == waltz.seed && playback.now(now) && now.metre == 3
        }
        main {
            playback.toggleGenre("techno")
            playback.toggleGenre("classical")
        }
        val techno = Tuning.of("techno" to 1)
        until("techno in four after removing the classical row", 20) {
            val piece = playback.piece.value
            piece != null && piece.seed != waltz.seed && piece.tuning == techno &&
                piece.changes.isEmpty() && playback.now(now) && now.metre == 4
        }
        assertEquals(playback.catalog.index("techno"), now.assigned(Now.KICK))
    }

    @Test
    fun changingGenresWhilePausedIsRecordedOnResume() {
        val initial = freshPiece()
        val changed = Tuning.of("funk" to 1)
        val original = initial.tuning
        val techno = playback.catalog.index("techno")
        val funk = playback.catalog.index("funk")
        val now = Now()
        assertTrue(!changed.has("techno") && funk >= 0 && techno >= 0)
        main { controller.pause() }
        // The speaker fades out briefly after the session reports Paused.
        var position = -1f
        until("speaker stops moving") {
            if (controller.isPlaying || playback.phase.value != Phase.Paused || !playback.now(now)) return@until false
            val previous = position
            position = now.pieceBar + now.phase
            position == previous
        }
        main { playback.tune(changed) }
        // Stay paused, with the old score still at the speaker.
        val checkUntil = SystemClock.elapsedRealtime() + 250
        until("bass selection stays silent") {
            assertTrue(!controller.isPlaying && playback.phase.value == Phase.Paused)
            assertTrue(playback.now(now))
            assertEquals(position, now.pieceBar + now.phase, 0f)
            assertEquals(techno, now.assigned(4))
            assertEquals(changed, playback.library.tuning.value)
            assertEquals(initial, playback.piece.value)
            SystemClock.elapsedRealtime() >= checkUntil
        }
        main { controller.play() }
        until("funk reaches the speaker and the recording", 25) {
            controller.isPlaying && playback.now(now) && now.assigned(4) == funk && now.cue == 1 &&
                playback.audible.value == changed && playback.piece.value?.changes?.singleOrNull()?.tuning == changed
        }
        main {
            playback.tune(original)
            playback.tune(changed)
            playback.tune(original)
        }
        until("Techno restores the original bass", 25) {
            controller.isPlaying && playback.now(now) && now.assigned(4) == techno && now.cue == 2 &&
                playback.audible.value == initial.tuning && playback.piece.value?.changes?.lastOrNull()?.tuning == initial.tuning
        }
        val recorded = main { playback.piece.value!! }
        assertEquals(initial.seed, recorded.seed)
        assertEquals(initial.tuning, recorded.tuning)
        assertEquals(listOf(changed, initial.tuning), recorded.changes.map { it.tuning })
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
        val initial = freshPiece(duo)
        assertTrue(main { playback.favourite() })
        assertTrue(main { playback.library.isFavourite(initial) })
        val now = Now()
        // Leave time to observe the initial tuning on replay, even on a slow device.
        until("first bar completed") { playback.now(now) && now.pieceBar >= 1 }
        val changed = author(0.6f)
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
        val initial = freshPiece(duo)
        val middle = author(0.6f)
        val later = author(0.7f)
        val manual = author(0.8f)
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
        val original = freshPiece(duo)
        val middle = author(0.6f)
        val edited = author(0.65f)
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
    fun editingGenerationNineKeepsItsComposerUntilSkip() = checkEditedReplay(9)

    @Test
    fun editingGenerationTenKeepsItsComposerUntilSkip() = checkEditedReplay(10)

    @Test
    fun editingTheCurrentGenerationKeepsItsComposerUntilSkip() = checkEditedReplay(CURRENT_GENERATION)

    private fun checkEditedReplay(generation: Int) {
        val current = freshPiece(duo)
        val target = author(0.6f)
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
