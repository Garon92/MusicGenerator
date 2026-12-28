package cz.garon.musicgenerator

import android.animation.ValueAnimator
import android.content.BroadcastReceiver
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.graphics.Color
import android.media.AudioManager
import android.os.Bundle
import android.os.PowerManager
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.core.content.ContextCompat
import androidx.media3.session.MediaController
import androidx.media3.session.SessionToken
import com.google.common.util.concurrent.ListenableFuture
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.ui.PlayerScreen
import cz.garon.musicgenerator.update.Updater

class MainActivity : ComponentActivity() {
    private lateinit var playback: Playback
    private var controller: ListenableFuture<MediaController>? = null
    private var still by mutableStateOf(false)
    private val batterySaver = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) = updateMotion()
    }

    private fun updateMotion() {
        still = !ValueAnimator.areAnimatorsEnabled() || getSystemService(PowerManager::class.java).isPowerSaveMode
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        enableEdgeToEdge(SystemBarStyle.dark(Color.TRANSPARENT), SystemBarStyle.dark(Color.TRANSPARENT))
        super.onCreate(savedInstanceState)
        volumeControlStream = AudioManager.STREAM_MUSIC
        playback = Playback.get(this)
        Updater.get(this)        // clears the package left from the last update
        setContent { PlayerScreen(playback, still) }
    }

    override fun onResume() {
        super.onResume()
        ContextCompat.registerReceiver(this, batterySaver, IntentFilter(PowerManager.ACTION_POWER_SAVE_MODE_CHANGED), ContextCompat.RECEIVER_NOT_EXPORTED)
        updateMotion()
    }

    override fun onPause() {
        unregisterReceiver(batterySaver)
        super.onPause()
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
