package cz.garon.musicgenerator

import android.app.PendingIntent
import android.content.Context
import android.content.Intent
import android.os.Bundle
import android.os.Looper
import androidx.annotation.OptIn
import androidx.media3.common.C
import androidx.media3.common.DeviceInfo
import androidx.media3.common.MediaItem
import androidx.media3.common.MediaMetadata
import androidx.media3.common.Player
import androidx.media3.common.SimpleBasePlayer
import androidx.media3.common.util.UnstableApi
import androidx.media3.session.CommandButton
import androidx.media3.session.DefaultMediaNotificationProvider
import androidx.media3.session.MediaSession
import androidx.media3.session.MediaSessionService
import androidx.media3.session.SessionCommand
import androidx.media3.session.SessionResult
import com.google.common.util.concurrent.Futures
import com.google.common.util.concurrent.ListenableFuture
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.Speaker
import cz.garon.musicgenerator.ui.Cover
import cz.garon.musicgenerator.ui.Words
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.flow.launchIn
import kotlinx.coroutines.flow.merge
import kotlinx.coroutines.flow.onEach

/**
 * Lets the music play with the app closed and the screen off, and shows it to the system: notification,
 * lock screen, headphones, watch, car.
 */
@OptIn(UnstableApi::class)
class PlayerService : MediaSessionService() {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main)
    private lateinit var playback: Playback
    private var session: MediaSession? = null

    override fun onCreate() {
        super.onCreate()
        playback = Playback.get(this)
        val player = MusicPlayer(this, playback)
        val open = PendingIntent.getActivity(this, 0, Intent(this, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP), PendingIntent.FLAG_IMMUTABLE)
        session = MediaSession.Builder(this, player).setSessionActivity(open).setCallback(Callback()).build()
        setMediaNotificationProvider(DefaultMediaNotificationProvider(this).apply { setSmallIcon(R.drawable.ic_notification) })
        combine(playback.piece, playback.library.favourites) { p, likes -> p != null && likes.any { it.sameVersion(p) } }
            .onEach { session?.setMediaButtonPreferences(buttons(it)) }.launchIn(scope)
        merge(playback.phase, playback.piece, playback.number, playback.audible, playback.library.tuning, playback.cast).onEach { player.refresh() }.launchIn(scope)
    }

    private fun buttons(favourite: Boolean) = listOf(
        CommandButton.Builder(if (favourite) CommandButton.ICON_HEART_FILLED else CommandButton.ICON_HEART_UNFILLED)
            .setDisplayName(getString(if (favourite) R.string.favourite_remove else R.string.favourite_add))
            .setSessionCommand(LIKE).setSlots(CommandButton.SLOT_BACK, CommandButton.SLOT_OVERFLOW).build(),
        CommandButton.Builder(CommandButton.ICON_NEXT)
            .setDisplayName(getString(R.string.next_piece))
            .setPlayerCommand(Player.COMMAND_SEEK_TO_NEXT).setSlots(CommandButton.SLOT_FORWARD).build(),
        CommandButton.Builder(CommandButton.ICON_STOP)
            .setDisplayName(getString(R.string.stop))
            .setPlayerCommand(Player.COMMAND_STOP).setSlots(CommandButton.SLOT_OVERFLOW).build(),
    )

    override fun onGetSession(controllerInfo: MediaSession.ControllerInfo) = session

    override fun onTaskRemoved(rootIntent: Intent?) {
        if (!playback.phase.value.wanted) {
            playback.stop()
            stopSelf()
        }
    }

    override fun onDestroy() {
        scope.cancel()
        playback.stop()
        session?.release()
        session = null
        super.onDestroy()
    }

    private inner class Callback : MediaSession.Callback {
        override fun onConnect(session: MediaSession, controller: MediaSession.ControllerInfo): MediaSession.ConnectionResult =
            MediaSession.ConnectionResult.AcceptedResultBuilder(session, controller)
                .setAvailableSessionCommands(MediaSession.ConnectionResult.DEFAULT_SESSION_COMMANDS.buildUpon().add(LIKE).build())
                .build()

        override fun onCustomCommand(session: MediaSession, controller: MediaSession.ControllerInfo, customCommand: SessionCommand, args: Bundle): ListenableFuture<SessionResult> {
            if (customCommand.customAction != LIKE.customAction) return super.onCustomCommand(session, controller, customCommand, args)
            playback.favourite()
            return Futures.immediateFuture(SessionResult(SessionResult.RESULT_SUCCESS))
        }

        /** The system's media card after a restart of the phone, or a button on the headphones. */
        override fun onPlaybackResumption(mediaSession: MediaSession, controller: MediaSession.ControllerInfo, isForPlayback: Boolean): ListenableFuture<MediaSession.MediaItemsWithStartPosition> {
            val item = MediaItem.Builder().setMediaId("resume").setMediaMetadata(Words.metadata(this@PlayerService, playback, null)).build()
            return Futures.immediateFuture(MediaSession.MediaItemsWithStartPosition(listOf(item), 0, C.TIME_UNSET))
        }
    }

    companion object {
        val LIKE = SessionCommand("cz.garon.musicgenerator.LIKE", Bundle.EMPTY)
    }
}

/** The endless music as the system wants to see a player: a playlist with the piece before, this one and the next. */
@OptIn(UnstableApi::class)
class MusicPlayer(private val context: Context, private val playback: Playback) : SimpleBasePlayer(Looper.getMainLooper()) {
    private var metadata: MediaMetadata? = null
    private var made: Any? = null

    fun refresh() = invalidateState()

    override fun getState(): State {
        val phase = playback.phase.value
        val number = playback.number.value
        val piece = playback.piece.value
        val key = listOf(number, piece?.seed, if (piece == null) playback.library.tuning.value to playback.cast.value else playback.audible.value)
        if (metadata == null || made != key) {
            metadata = Words.metadata(context, playback, piece)
            made = key
        }
        val item = MediaItemData.Builder(number).setMediaItem(MediaItem.Builder().setMediaId("piece-$number").build()).setMediaMetadata(metadata).setIsDynamic(true).build()
        val before = MediaItemData.Builder(number - 1).setMediaItem(MediaItem.Builder().setMediaId("piece-${number - 1}").build()).build()
        val after = MediaItemData.Builder(number + 1).setMediaItem(MediaItem.Builder().setMediaId("piece-${number + 1}").build()).build()
        return State.Builder()
            .setAvailableCommands(COMMANDS)
            .setPlaylist(listOf(before, item, after))
            .setCurrentMediaItemIndex(1)
            .setAudioAttributes(androidx.media3.common.AudioAttributes.Builder().setUsage(C.USAGE_MEDIA).setContentType(C.AUDIO_CONTENT_TYPE_MUSIC).build())
            .setDeviceInfo(DeviceInfo.Builder(DeviceInfo.PLAYBACK_TYPE_LOCAL).build())
            .setPlayWhenReady(phase.wanted, Player.PLAY_WHEN_READY_CHANGE_REASON_USER_REQUEST)
            .setPlaybackSuppressionReason(if (phase == Phase.Interrupted) Player.PLAYBACK_SUPPRESSION_REASON_TRANSIENT_AUDIO_FOCUS_LOSS else Player.PLAYBACK_SUPPRESSION_REASON_NONE)
            .setPlaybackState(
                when (phase) {
                    Phase.Stopped -> Player.STATE_IDLE
                    Phase.Loading -> Player.STATE_BUFFERING
                    else -> Player.STATE_READY
                },
            )
            .build()
    }

    private fun done(): ListenableFuture<*> = Futures.immediateVoidFuture()

    override fun handlePrepare() = done()

    override fun handleSetPlayWhenReady(playWhenReady: Boolean): ListenableFuture<*> {
        if (playWhenReady) playback.play() else playback.pause()
        return done()
    }

    override fun handleStop(): ListenableFuture<*> {
        playback.stop()
        return done()
    }

    override fun handleRelease() = done()

    override fun handleSetMediaItems(mediaItems: MutableList<MediaItem>, startIndex: Int, startPositionMs: Long) = done()

    override fun handleSeek(mediaItemIndex: Int, positionMs: Long, seekCommand: Int): ListenableFuture<*> {
        when (seekCommand) {
            Player.COMMAND_SEEK_TO_NEXT, Player.COMMAND_SEEK_TO_NEXT_MEDIA_ITEM -> playback.next()
            Player.COMMAND_SEEK_TO_PREVIOUS, Player.COMMAND_SEEK_TO_PREVIOUS_MEDIA_ITEM -> playback.previous()
        }
        return done()
    }

    companion object {
        private val COMMANDS = Player.Commands.Builder().addAll(
            Player.COMMAND_PLAY_PAUSE, Player.COMMAND_PREPARE, Player.COMMAND_STOP, Player.COMMAND_RELEASE,
            Player.COMMAND_SEEK_TO_NEXT, Player.COMMAND_SEEK_TO_NEXT_MEDIA_ITEM, Player.COMMAND_SEEK_TO_PREVIOUS, Player.COMMAND_SEEK_TO_PREVIOUS_MEDIA_ITEM,
            Player.COMMAND_GET_CURRENT_MEDIA_ITEM, Player.COMMAND_GET_TIMELINE, Player.COMMAND_GET_METADATA, Player.COMMAND_GET_AUDIO_ATTRIBUTES,
            Player.COMMAND_SET_MEDIA_ITEM, Player.COMMAND_CHANGE_MEDIA_ITEMS,
        ).build()
    }
}
