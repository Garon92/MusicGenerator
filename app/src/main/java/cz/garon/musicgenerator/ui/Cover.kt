package cz.garon.musicgenerator.ui

import android.graphics.Bitmap
import android.graphics.BlendMode
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.graphics.PorterDuff
import android.graphics.PorterDuffXfermode
import android.graphics.RadialGradient
import android.graphics.Shader
import android.os.Build
import androidx.compose.ui.graphics.toArgb
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.model.Tuning
import java.io.ByteArrayOutputStream
import kotlin.math.PI
import kotlin.math.cos
import kotlin.math.sin
import kotlin.random.Random

/** A picture for the notification and the lock screen, painted from the colours of the styles; each piece has its own. */
object Cover {
    private const val SIZE = 384

    fun png(catalog: Catalog, t: Tuning, seed: Long): ByteArray {
        val out = ByteArrayOutputStream()
        val b = paint(catalog, t, seed, SIZE)
        b.compress(Bitmap.CompressFormat.PNG, 100, out)
        b.recycle()
        return out.toByteArray()
    }

    fun paint(catalog: Catalog, t: Tuning, seed: Long, size: Int): Bitmap {
        val bitmap = Bitmap.createBitmap(size, size, Bitmap.Config.ARGB_8888)
        val c = Canvas(bitmap)
        val r = Random(seed)
        val s = size.toFloat()
        c.drawColor(Ink.night.toArgb())
        val glow = Paint(Paint.ANTI_ALIAS_FLAG).apply { add() }
        val shares = t.mix.map { catalog.color(it.style).toArgb() to it.weight }
        shares.forEach { (color, w) ->
            val x = s * (0.15f + 0.7f * r.nextFloat())
            val y = s * (0.15f + 0.7f * r.nextFloat())
            val radius = s * (0.35f + 0.45f * w)
            glow.shader = RadialGradient(x, y, radius, intArrayOf(color and 0xFFFFFF or (0x80 shl 24), color and 0xFFFFFF), null, Shader.TileMode.CLAMP)
            c.drawCircle(x, y, radius, glow)
        }
        val line = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            style = Paint.Style.STROKE
            strokeJoin = Paint.Join.ROUND
            add()
        }
        repeat(9) { i ->
            var at = r.nextFloat()
            val color = (shares.firstOrNull { (_, w) -> at -= w; at <= 0f } ?: shares.last()).first
            val lobes = 2 + r.nextInt(5)
            val phase = r.nextFloat() * 6.28f
            val amp = s * (0.015f + 0.05f * r.nextFloat())
            val base = s * (0.16f + 0.024f * i)
            val path = Path()
            for (k in 0..180) {
                val a = k / 180f * 2 * PI.toFloat()
                val d = base + amp * (0.65f * sin(lobes * a + phase) + 0.35f * sin((lobes + 1) * a - phase * 1.7f))
                val x = s / 2 + d * cos(a)
                val y = s / 2 + d * sin(a)
                if (k == 0) path.moveTo(x, y) else path.lineTo(x, y)
            }
            path.close()
            line.color = color and 0xFFFFFF or (0x38 shl 24)
            line.strokeWidth = s * 0.022f
            c.drawPath(path, line)
            line.color = color and 0xFFFFFF or (0xD8 shl 24)
            line.strokeWidth = s * 0.0055f
            c.drawPath(path, line)
        }
        return bitmap
    }

    private fun Paint.add() {
        if (Build.VERSION.SDK_INT >= 29) blendMode = BlendMode.PLUS else xfermode = PorterDuffXfermode(PorterDuff.Mode.ADD)
    }
}
