package cz.garon.musicgenerator.engine

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.media.AudioFocusRequest
import android.media.AudioManager
import androidx.core.content.ContextCompat

/** Good manners among other apps: who may sound now, and what happens when the headphones are pulled out. */
class Focus(private val context: Context, private val on: Listener) {
    interface Listener {
        /** Another app plays instead of us; [soon] = only for a moment, e.g. a call. */
        fun lost(soon: Boolean)
        fun back()

        /** Headphones or a Bluetooth speaker are gone; the phone must not start to shout. */
        fun unplugged()
    }

    private val audio = context.getSystemService(AudioManager::class.java)
    private var held = false
    private var listening = false

    // The system itself turns us down for a notification or navigation.
    private val request = AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
        .setAudioAttributes(Speaker.ATTRIBUTES)
        .setAcceptsDelayedFocusGain(true)
        .setOnAudioFocusChangeListener { change ->
            when (change) {
                AudioManager.AUDIOFOCUS_GAIN -> on.back()
                AudioManager.AUDIOFOCUS_LOSS -> {
                    held = false
                    on.lost(false)
                }
                AudioManager.AUDIOFOCUS_LOSS_TRANSIENT -> on.lost(true)
            }
        }
        .build()

    private val receiver = object : BroadcastReceiver() {
        override fun onReceive(c: Context?, i: Intent?) {
            if (i?.action == AudioManager.ACTION_AUDIO_BECOMING_NOISY) on.unplugged()
        }
    }

    enum class Answer { Granted, Later, Refused }

    fun ask(): Answer {
        if (!listening) {
            ContextCompat.registerReceiver(context, receiver, IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY), ContextCompat.RECEIVER_NOT_EXPORTED)
            listening = true
        }
        if (held) return Answer.Granted
        return when (audio.requestAudioFocus(request)) {
            AudioManager.AUDIOFOCUS_REQUEST_GRANTED -> Answer.Granted.also { held = true }
            AudioManager.AUDIOFOCUS_REQUEST_DELAYED -> Answer.Later
            else -> Answer.Refused
        }
    }

    fun leave() {
        audio.abandonAudioFocusRequest(request)
        held = false
        if (listening) {
            context.unregisterReceiver(receiver)
            listening = false
        }
    }
}
