package cz.garon.musicgenerator

import android.animation.ValueAnimator
import android.content.ComponentName
import android.graphics.Color
import android.media.AudioManager
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.media3.session.MediaController
import androidx.media3.session.SessionToken
import com.google.common.util.concurrent.ListenableFuture
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.ui.PlayerScreen
import cz.garon.musicgenerator.update.Updater

class MainActivity : ComponentActivity() {
    private lateinit var playback: Playback
    private var controller: ListenableFuture<MediaController>? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        enableEdgeToEdge(SystemBarStyle.dark(Color.TRANSPARENT), SystemBarStyle.dark(Color.TRANSPARENT))
        super.onCreate(savedInstanceState)
        volumeControlStream = AudioManager.STREAM_MUSIC
        playback = Playback.get(this)
        Updater.get(this)        // clears the package left from the last update
        setContent { PlayerScreen(playback, still = !ValueAnimator.areAnimatorsEnabled()) }
    }

    override fun onStart() {
        super.onStart()
        playback.looking(true)
        // Connecting starts the media service, so the music can go on when this screen is gone.
        controller = MediaController.Builder(this, SessionToken(this, ComponentName(this, PlayerService::class.java))).buildAsync()
    }

    override fun onStop() {
        controller?.let { MediaController.releaseFuture(it) }
        controller = null
        playback.looking(false)
        super.onStop()
    }
}
