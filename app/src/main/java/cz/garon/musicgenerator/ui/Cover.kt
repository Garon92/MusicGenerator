package cz.garon.musicgenerator.ui

import android.graphics.Bitmap
import android.graphics.Canvas
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.toArgb
import androidx.core.graphics.createBitmap
import cz.garon.musicgenerator.engine.Cast
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.Tuning
import java.io.ByteArrayOutputStream
import kotlin.math.PI
import kotlin.random.Random

/** The picture in the notification and on the lock screen: the ring with the signs of those who play. Each piece bends it its own way. */
object Cover {
    private const val SIZE = 384

    fun png(cast: Cast?, catalog: Catalog, t: Tuning, seed: Long): ByteArray {
        val out = ByteArrayOutputStream()
        val b = paint(cast, catalog, t, seed, SIZE)
        b.compress(Bitmap.CompressFormat.PNG, 100, out)
        b.recycle()
        return out.toByteArray()
    }

    fun paint(cast: Cast?, catalog: Catalog, t: Tuning, seed: Long, size: Int): Bitmap {
        val bitmap = createBitmap(size, size)
        val canvas = Canvas(bitmap)
        val s = size.toFloat()
        canvas.drawColor(Ink.night.toArgb())
        val dance = Dance().pose(Random(seed).nextFloat() * 20 * PI.toFloat())
        fun sign(style: Style, x: Float, y: Float, size: Float, color: Color = style.color) = Neon.sign(canvas, style.id, x - size / 2, y - size / 2, size, color.toArgb(), lit = true)
        if (cast != null) {
            val crew = Crew(cast, t)
            Ribbon().run {
                mix(crew.around().map { (_, color) -> color to 1f / crew.size })
                draw(canvas, s / 2, s / 2, s * 1.06f, dance)
            }
            val one = s * if (crew.size == 2) 0.25f else 0.185f
            crew.forEachIndexed { x, (style, color) -> sign(style, s / 2 + (x - (crew.size - 1) / 2f) * one * 1.12f, s / 2, one, color) }
            return bitmap
        }
        val mix = t.mix.sortedByDescending { it.weight }.mapNotNull { share -> catalog.style(share.style)?.let { it to share.weight } }
        Ribbon().run {
            mix(mix.map { (style, share) -> style.color to share })
            draw(canvas, s / 2, s / 2, s * 1.06f, dance)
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
            row.forEachIndexed { x, (style) -> sign(style, s / 2 + (x - (row.size - 1) / 2f) * step, s / 2 + (y - (rows.size - 1) / 2f) * step, one) }
        }
        return bitmap
    }
}
