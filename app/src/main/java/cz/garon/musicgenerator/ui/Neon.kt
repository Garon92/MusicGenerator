package cz.garon.musicgenerator.ui

import android.graphics.Bitmap
import android.graphics.BlendMode
import android.graphics.Canvas
import android.graphics.ComposeShader
import android.graphics.Matrix
import android.graphics.Paint
import android.graphics.Path
import android.graphics.PorterDuff
import android.graphics.PorterDuffXfermode
import android.graphics.RadialGradient
import android.graphics.RectF
import android.graphics.Shader
import android.graphics.SweepGradient
import android.os.Build
import androidx.compose.foundation.Canvas
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.drawIntoCanvas
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.toArgb
import androidx.core.graphics.ColorUtils
import androidx.core.graphics.PathParser
import androidx.core.graphics.createBitmap
import androidx.core.graphics.withTranslation
import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.max
import kotlin.math.sin
import kotlin.math.sqrt

// The web player draws the signs and the ribbon from the same shapes and numbers (docs/player). A plain
// Android canvas, so that the picture in the notification can have them as well.

/** The sign of a genre as a neon tube. Lit = chosen. */
@Composable
internal fun Sign(id: String, color: Color, modifier: Modifier = Modifier, lit: Boolean = false) {
    val tint = color.toArgb()
    Canvas(modifier) { drawIntoCanvas { Neon.sign(it.nativeCanvas, id, 0f, 0f, size.minDimension, tint, lit) } }
}

internal object Neon {
    /** The moods have a smile. */
    private const val SMILE = "M2.5 12a9.5 9.5 0 1 0 19 0a9.5 9.5 0 1 0-19 0M8.5 9v.6M15.5 9v.6M7.3 14.2q4.7 4.9 9.4 0"
    private const val WHITE = 0xFFFFFFFF.toInt()
    private val paths = HashMap<String, Path>()
    private val pen = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeCap = Paint.Cap.ROUND
        strokeJoin = Paint.Join.ROUND
    }

    /** One line drawn three times: glow, light and tube. */
    fun sign(canvas: Canvas, id: String, x: Float, y: Float, size: Float, color: Int, lit: Boolean) {
        val path = paths.getOrPut(id) { PathParser.createPathFromPathData(SIGNS[id] ?: SMILE) }
        fun line(width: Float, tint: Int, alpha: Float) {
            pen.strokeWidth = width
            pen.color = ColorUtils.setAlphaComponent(tint, (alpha * 255).toInt())
            canvas.drawPath(path, pen)
        }
        canvas.withTranslation(x, y) {
            scale(size / 24, size / 24)
            line(5f, color, if (lit) .2f else .1f)
            line(2.8f, color, if (lit) .5f else .24f)
            line(1.4f, ColorUtils.blendARGB(color, WHITE, if (lit) .68f else .22f), 1f)
        }
    }

    fun Paint.add() {
        if (Build.VERSION.SDK_INT >= 29) blendMode = BlendMode.PLUS else xfermode = PorterDuffXfermode(PorterDuff.Mode.ADD)
    }
}

/**
 * The ribbon around the chosen genres: each of them lights an arc as long as its share. It lives in a square
 * of 400 units and leaves the middle clear for the names. All the fine strands are one mesh, because
 * thousands of moving strokes would keep the phone busy.
 */
internal class Ribbon {
    private var mix: List<Pair<Color, Float>>? = null
    private val places = FloatArray(STRANDS * POINTS * 6)
    private val tints = IntArray(places.size)      // Androids before 10 want as many colours as coordinates
    private val center = FloatArray(POINTS)
    private val span = FloatArray(POINTS)
    private val bend = FloatArray(POINTS)
    private val threads = Paint(Paint.ANTI_ALIAS_FLAG).apply { with(Neon) { add() } }
    private val glow = Paint(Paint.ANTI_ALIAS_FLAG)
    private var sheet: Bitmap? = null

    fun colors(mix: List<Pair<Color, Float>>) {
        if (mix == this.mix) return
        this.mix = mix
        val lit = if (mix.isEmpty()) .55f else 1f
        val stops = arcs(mix)
        // Zero is at the top, the canvas counts from the right.
        val around = SweepGradient(0f, 0f, IntArray(stops.size) { argb(1f, stops[it].second) }, FloatArray(stops.size) { stops[it].first })
        around.setLocalMatrix(Matrix().apply { setRotate(-90f) })
        val falloff = RadialGradient(0f, 0f, 200f, IntArray(HALO.size) { argb(HALO[it].second * lit, NONE) }, FloatArray(HALO.size) { HALO[it].first }, Shader.TileMode.CLAMP)
        glow.shader = ComposeShader(around, falloff, PorterDuff.Mode.DST_IN)

        for (i in 0 until POINTS) {
            val at = (i / POINTS.toFloat() + .25f) % 1
            val k = stops.indexOfLast { it.first <= at }.coerceAtMost(stops.size - 2)
            val (from, a) = stops[k]
            val (to, b) = stops[k + 1]
            val t = (at - from) / (to - from).coerceAtLeast(1e-6f)
            val rgb = FloatArray(3) { a[it] + (b[it] - a[it]) * t }
            for (strand in 0 until STRANDS) {
                val back = strand >= STRANDS / 2
                val main = strand % (STRANDS / 2) == EACH
                val alpha = lit * if (main) (if (back) .55f else .85f) else (if (back) .24f else .35f)
                val v = 3 * (strand * POINTS + i)
                tints[v] = argb(0f, rgb)
                tints[v + 1] = argb(alpha, rgb)
                tints[v + 2] = tints[v]
            }
        }
    }

    /** The bass moves the whole ribbon, the higher tones open its strands. */
    fun shape(phase: Float, bass: Float, mid: Float, high: Float, size: Float) {
        for (layer in 0..1) {
            val t = if (layer == 0) phase else 2 - phase * .73f
            for (i in 0 until POINTS) {
                val a = ANGLE[i]
                center[i] = bass * 4 + 5 * sin(2 * a + t * .7f) + (8 + 4 * bass) * sin(3 * a - t) + (5 + 2 * mid) * cos((5 + layer) * a + t * 1.4f)
                span[i] = (14 + 3 * mid) * cos(3 * a + t * .75f) + (4 + 3 * high) * sin(7 * a - t)
                bend[i] = 6 * sin(4 * a + t) + 2 * cos(9 * a - t)
            }
            for (strand in -EACH..EACH) {
                val u = strand / EACH.toFloat()
                // A soft edge on both sides stands for the line, never thinner than a pixel.
                val half = if (strand == 0) 1.7f else max(.85f, 400 / size)
                var v = 6 * POINTS * (layer * (2 * EACH + 1) + strand + EACH)
                for (i in 0 until POINTS) {
                    val offset = center[i] + u * span[i] + u * u * bend[i]
                    val radius = 155 + offset / sqrt(1 + offset * offset / 1800)
                    for (edge in -1..1) {
                        places[v++] = COS[i] * (radius + edge * half)
                        places[v++] = SIN[i] * (radius + edge * half)
                    }
                }
            }
        }
    }

    fun draw(canvas: Canvas, x: Float, y: Float, size: Float) {
        // The graphics processor takes a mesh since Android 10.
        if (canvas.isHardwareAccelerated && Build.VERSION.SDK_INT < 29) {
            val image = sheet ?: createBitmap(360, 360).also { sheet = it }
            image.eraseColor(0)
            paint(Canvas(image), 180f, 180f, 360f)
            canvas.drawBitmap(image, null, RectF(x - size / 2, y - size / 2, x + size / 2, y + size / 2), Paint(Paint.FILTER_BITMAP_FLAG))
        } else paint(canvas, x, y, size)
    }

    private fun paint(canvas: Canvas, x: Float, y: Float, size: Float) = canvas.withTranslation(x, y) {
        scale(size / 400, size / 400)
        drawCircle(0f, 0f, 200f, glow)
        drawVertices(Canvas.VertexMode.TRIANGLES, places.size, places, 0, null, 0, tints, 0, MESH, 0, MESH.size, threads)
    }

    companion object {
        private const val POINTS = 192
        private const val EACH = 9                      // strands on either side of the main one
        private const val STRANDS = 2 * (2 * EACH + 1)  // two layers
        private val ANGLE = FloatArray(POINTS) { it * 2 * PI.toFloat() / POINTS }
        private val COS = FloatArray(POINTS) { cos(ANGLE[it]) }
        private val SIN = FloatArray(POINTS) { sin(ANGLE[it]) }
        private val NONE = FloatArray(3)
        private val HALO = listOf(0f to 0f, .48f to .025f, .64f to .083f, .78f to .32f, .88f to .12f, 1f to 0f)

        // Outer edge, line and inner edge at every point: two strips of triangles for each strand.
        private val MESH = ShortArray(STRANDS * POINTS * 12).also { out ->
            var n = 0
            for (strand in 0 until STRANDS) for (i in 0 until POINTS) for (side in 0..1) {
                val a = 3 * (strand * POINTS + i) + side
                val b = 3 * (strand * POINTS + (i + 1) % POINTS) + side
                for (corner in intArrayOf(a, a + 1, b, b, a + 1, b + 1)) out[n++] = corner.toShort()
            }
        }

        private fun argb(alpha: Float, rgb: FloatArray) = Color(rgb[0] / 255, rgb[1] / 255, rgb[2] / 255, alpha.coerceIn(0f, 1f)).toArgb()

        /** The same colour a little further round the circle. */
        private fun turn(rgb: FloatArray, degrees: Float): FloatArray {
            val (r, g, b) = rgb
            val top = rgb.max()
            val span = (top - rgb.min()).takeIf { it > 0 } ?: 1f
            val hue = when (top) {
                r -> (g - b) / span
                g -> 2 + (b - r) / span
                else -> 4 + (r - g) / span
            }
            fun at(n: Int): Float {
                val k = (n + hue + degrees / 60).mod(6f)
                return top - span * minOf(k, 4 - k).coerceIn(0f, 1f)
            }
            return floatArrayOf(at(5), at(3), at(1))
        }

        private fun arcs(mix: List<Pair<Color, Float>>): List<Pair<Float, FloatArray>> {
            if (mix.isEmpty()) {
                val light = floatArrayOf(66f, 68f, 86f)
                return listOf(0f to light, .5f to floatArrayOf(40f, 42f, 56f), 1f to light)
            }
            val stops = mutableListOf<Pair<Float, FloatArray>>()
            val wide = if (mix.size == 1) 34f else 16f
            var from = 0f
            for ((color, share) in mix) {
                val rgb = floatArrayOf(color.red * 255, color.green * 255, color.blue * 255)
                for ((at, degrees) in listOf(.18f to -wide, .5f to 0f, .82f to wide)) stops += from + share * at to turn(rgb, degrees)
                from += share
            }
            // Two far colours meet in grey. Brighten that point.
            fun seam(x: FloatArray, y: FloatArray) = FloatArray(3) { (x[it] + y[it]) / 2 }.let { m -> FloatArray(3) { m[it] * 235 / m.max() } }
            val ends = seam(stops.last().second, stops.first().second)
            return buildList {
                add(0f to ends)
                stops.forEachIndexed { i, stop ->
                    add(stop)
                    if (i % 3 == 2 && i < stops.lastIndex) add((stop.first + stops[i + 1].first) / 2 to seam(stop.second, stops[i + 1].second))
                }
                add(1f to ends)
            }
        }
    }
}
