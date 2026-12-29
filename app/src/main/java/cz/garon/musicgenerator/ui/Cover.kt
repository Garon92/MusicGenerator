package cz.garon.musicgenerator.ui

import android.graphics.Bitmap
import android.graphics.Canvas
import androidx.compose.ui.graphics.toArgb
import androidx.core.graphics.createBitmap
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.model.Tuning
import java.io.ByteArrayOutputStream
import kotlin.math.PI
import kotlin.random.Random

/** The picture in the notification and on the lock screen: the ribbon with the signs of the genres. Each piece bends it its own way. */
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
        val bitmap = createBitmap(size, size)
        val canvas = Canvas(bitmap)
        val s = size.toFloat()
        val mix = t.mix.sortedByDescending { it.weight }
        canvas.drawColor(Ink.night.toArgb())
        Ribbon().run {
            colors(mix.map { catalog.color(it.style) to it.weight })
            shape(Random(seed).nextFloat() * 20 * PI.toFloat(), 0.3f, 0.3f, 0.3f, s)
            draw(canvas, s / 2, s / 2, s * 1.06f)
        }
        // One big sign, or two rows of smaller ones.
        val rows = if (mix.size < 3) listOf(mix) else mix.chunked((mix.size + 1) / 2)
        val one = s * when (mix.size) {
            0, 1 -> 0.34f
            2 -> 0.22f
            3, 4 -> 0.18f
            else -> 0.15f
        }
        val step = one * 1.22f
        rows.forEachIndexed { y, row ->
            row.forEachIndexed { x, share ->
                Neon.sign(
                    canvas, share.style, s / 2 + (x - (row.size - 1) / 2f) * step - one / 2, s / 2 + (y - (rows.size - 1) / 2f) * step - one / 2,
                    one, catalog.color(share.style).toArgb(), lit = true,
                )
            }
        }
        return bitmap
    }
}
