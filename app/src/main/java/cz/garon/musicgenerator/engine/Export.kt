package cz.garon.musicgenerator.engine

import android.content.Context
import android.media.MediaCodec
import android.media.MediaCodecInfo
import android.media.MediaFormat
import android.media.MediaMuxer
import android.net.Uri
import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.Piece
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.currentCoroutineContext
import kotlinx.coroutines.ensureActive
import kotlinx.coroutines.withContext
import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.math.roundToInt

/** Writes one whole piece into an M4A file, faster than it would play. */
object Export {
    data class Request(val piece: Piece, val mix: ListeningMix)

    private const val RATE = 48000
    private const val CHUNK = 1024

    suspend fun save(
        context: Context, catalog: Catalog, piece: Piece, to: Uri,
        mix: ListeningMix = ListeningMix(), progress: (Float) -> Unit,
    ) = withContext(Dispatchers.Default) {
        val recording = Recording(catalog)
        if (mix.changed) require(!mix.silent && recording.map(piece)?.audible(mix) == true)
        val handle = Native.create(context.assets, RATE, piece.seed, 3, 170, true)
        try {
            Native.mix(handle, mix)
            recording.play(handle, piece)
            context.contentResolver.openFileDescriptor(to, "rwt")!!.use { file ->
                val format = MediaFormat.createAudioFormat(MediaFormat.MIMETYPE_AUDIO_AAC, RATE, 2).apply {
                    setInteger(MediaFormat.KEY_BIT_RATE, 256_000)
                    setInteger(MediaFormat.KEY_AAC_PROFILE, MediaCodecInfo.CodecProfileLevel.AACObjectLC)
                    setInteger(MediaFormat.KEY_MAX_INPUT_SIZE, CHUNK * 4)
                }
                val codec = MediaCodec.createEncoderByType(MediaFormat.MIMETYPE_AUDIO_AAC)
                val muxer = MediaMuxer(file.fileDescriptor, MediaMuxer.OutputFormat.MUXER_OUTPUT_MPEG_4)
                try {
                    codec.configure(format, null, null, MediaCodec.CONFIGURE_FLAG_ENCODE)
                    codec.start()
                    write(handle, codec, muxer, progress)
                } finally {
                    runCatching { codec.stop() }
                    codec.release()
                    runCatching { muxer.stop() }
                    muxer.release()
                }
            }
        } finally {
            Native.destroy(handle)
        }
    }

    private suspend fun write(handle: Long, codec: MediaCodec, muxer: MediaMuxer, progress: (Float) -> Unit) {
        val sound = ByteBuffer.allocateDirect(CHUNK * 8).order(ByteOrder.nativeOrder())
        val floats = sound.asFloatBuffer()
        val now = Now()
        val info = MediaCodec.BufferInfo()
        var frame = 0L
        var end = Long.MAX_VALUE               // known less than half a second ahead: where the next piece begins
        var track = -1
        var fed = false
        while (true) {
            currentCoroutineContext().ensureActive()
            if (!fed) {
                val i = codec.dequeueInputBuffer(10_000)
                if (i >= 0) {
                    if (frame >= end) {
                        codec.queueInputBuffer(i, 0, 0, frame * 1_000_000 / RATE, MediaCodec.BUFFER_FLAG_END_OF_STREAM)
                        fed = true
                    } else {
                        Native.render(handle, sound, CHUNK, 0f)
                        val input = codec.getInputBuffer(i)!!.order(ByteOrder.nativeOrder()).asShortBuffer()
                        for (k in 0 until CHUNK) {
                            val left = end - frame - k
                            val gain = if (left >= FADE) 1f else (left.coerceAtLeast(0) / FADE.toFloat()).let { it * it }
                            for (c in 0..1) input.put((floats.get(2 * k + c) * gain * 32767f).roundToInt().coerceIn(-32768, 32767).toShort())
                        }
                        codec.queueInputBuffer(i, 0, CHUNK * 4, frame * 1_000_000 / RATE, 0)
                        frame += CHUNK
                        if (end == Long.MAX_VALUE && Native.now(handle, frame, now.v)) {
                            if (frame % (CHUNK * 40) == 0L) progress((now.pieceBar + now.phase) / now.pieceBars.coerceAtLeast(1))
                            // The composer is always 0.4 s ahead, so the first bar of the next piece is already there.
                            val ahead = Now()
                            if (Native.now(handle, frame + RATE * 2 / 5, ahead.v) && ahead.piece > 0) end = frame + RATE * 2 / 5 - (ahead.phase * ahead.barSeconds * RATE).toLong()
                        }
                    }
                }
            }
            while (true) {
                val o = codec.dequeueOutputBuffer(info, if (fed) 10_000 else 0)
                if (o == MediaCodec.INFO_OUTPUT_FORMAT_CHANGED) {
                    track = muxer.addTrack(codec.outputFormat)
                    muxer.start()
                } else if (o >= 0) {
                    if (info.size > 0 && track >= 0 && info.flags and MediaCodec.BUFFER_FLAG_CODEC_CONFIG == 0) muxer.writeSampleData(track, codec.getOutputBuffer(o)!!, info)
                    codec.releaseOutputBuffer(o, false)
                    if (info.flags and MediaCodec.BUFFER_FLAG_END_OF_STREAM != 0) return
                } else break
            }
        }
    }

    private const val FADE = 14_400L
}
