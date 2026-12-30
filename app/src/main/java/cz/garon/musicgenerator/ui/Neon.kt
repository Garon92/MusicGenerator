package cz.garon.musicgenerator.ui

import android.graphics.Bitmap
import android.graphics.BlendMode
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.graphics.PorterDuff
import android.graphics.PorterDuffXfermode
import android.graphics.RadialGradient
import android.graphics.RectF
import android.graphics.Shader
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
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.exp
import kotlin.math.max
import kotlin.math.min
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
 * Colours of those who play together. Genres of one family could not be told apart, so everybody moves away from those
 * before him, as little as it takes: a little round the circle, a little paler. The web does the same (docs/player/orbit.js).
 */
internal fun apart(colors: List<Color>): List<Color> {
    val chosen = ArrayList<FloatArray>()
    for (color in colors) {
        val own = color.rgb()
        var best = own
        var most = Float.NEGATIVE_INFINITY
        for (degrees in listOf(0f, 25f, -25f, 50f, -50f)) for (pale in listOf(0f, .22f, .44f)) {
            val moved = turn(own, degrees)
            val rgb = FloatArray(3) { moved[it] + (255 - moved[it]) * pale }
            val far = chosen.minOfOrNull { other -> sqrt((0..2).fold(0f) { sum, i -> sum + (other[i] - rgb[i]) * (other[i] - rgb[i]) }) } ?: 150f
            val worth = min(150f, far) - .5f * abs(degrees) - 50 * pale
            if (worth > most) {
                most = worth
                best = rgb
            }
        }
        chosen += best
    }
    return chosen.map { Color(argb(1f, it)) }
}

private fun Color.rgb() = floatArrayOf(red * 255, green * 255, blue * 255)

private fun argb(alpha: Float, rgb: FloatArray) = argb(alpha, rgb[0], rgb[1], rgb[2])

private fun argb(alpha: Float, r: Float, g: Float, b: Float) =
    ((alpha.coerceIn(0f, 1f) * 255).toInt() shl 24) or (r.toInt().coerceIn(0, 255) shl 16) or (g.toInt().coerceIn(0, 255) shl 8) or b.toInt().coerceIn(0, 255)

private fun hue(rgb: FloatArray): Float {
    val (r, g, b) = rgb
    val top = rgb.max()
    val span = (top - rgb.min()).takeIf { it > 0 } ?: 1f
    return when (top) {
        r -> (g - b) / span
        g -> 2 + (b - r) / span
        else -> 4 + (r - g) / span
    }
}

/** The same colour a little further round the circle. */
private fun turn(rgb: FloatArray, degrees: Float): FloatArray {
    val top = rgb.max()
    val span = top - rgb.min()
    val hue = hue(rgb) + degrees / 60
    fun at(n: Int): Float {
        val k = (n + hue).mod(6f)
        return top - span * min(k, 4 - k).coerceIn(0f, 1f)
    }
    return floatArrayOf(at(5), at(3), at(1))
}

/**
 * The ring around the chosen genres: each of them has an arc, see [Dance] for how it moves. It lives in a square of 400
 * units and leaves the middle clear for the names. All the fine strands are one mesh, because thousands of moving strokes
 * would keep the phone busy.
 */
internal class Ribbon {
    /** [who] of those who play, [ALL] = nobody can say who plays what, -1 = a genre that waits for its song. */
    private class Arc(val color: Color, val share: Float, val who: Int, wide: Float) {
        val rgb = color.rgb()
        val tints = arrayOf(turn(rgb, -wide), rgb, turn(rgb, wide))
        val halo = lamp(HALO, 200f) { rgb }
        val spark = lamp(SPARK, 1f) { at -> if (at > .2f) rgb else FloatArray(3) { rgb[it] + (255 - rgb[it]) * .75f } }
        var from = 0f
        var size = share
        var light = .5f

        private fun lamp(falls: Array<FloatArray>, radius: Float, tint: (Float) -> FloatArray) = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            shader = RadialGradient(0f, 0f, radius, IntArray(falls.size) { argb(falls[it][1], tint(falls[it][0])) }, FloatArray(falls.size) { falls[it][0] }, Shader.TileMode.CLAMP)
            with(Neon) { add() }
        }
    }

    private var asked: Any? = null
    private var arcs = emptyList<Arc>()
    private var settled = 0f
    private val places = FloatArray(STRANDS * POINTS * 6)
    private val tints = IntArray(places.size)      // Androids before 10 want as many colours as coordinates
    private val center = FloatArray(POINTS)
    private val span = FloatArray(POINTS)
    private val bend = FloatArray(POINTS)
    private val push = FloatArray(POINTS)
    private val open = FloatArray(POINTS)
    private val stops = FloatArray(5 * 64)         // place, red, green, blue, light
    private val threads = Paint(Paint.ANTI_ALIAS_FLAG).apply { with(Neon) { add() } }
    private var sheet: Bitmap? = null

    /**
     * The genres with their shares from the top clockwise. [players] = where in the list those are who play, in the order of
     * the numbers that the notes carry. Without them nobody can say who plays what, and every note goes round the whole ring.
     */
    fun mix(mix: List<Pair<Color, Float>>, players: List<Int> = emptyList()) {
        val wish = mix to players
        if (wish == asked) return
        asked = wish
        val wide = if (mix.size == 1) 34f else 14f
        arcs = mix.mapIndexed { i, (color, share) -> Arc(color, share, if (players.isEmpty()) ALL else players.indexOf(i), wide) }
        settled = -1f
    }

    /** Arcs grow and shrink with whoever is heard, but everybody keeps a piece. */
    private fun settle(dance: Dance) {
        val ease = if (settled < 0) 1f else 1 - exp((settled - dance.time) / .07f)
        settled = dance.time
        var sum = 0f
        for (arc in arcs) sum += wish(arc, dance)
        var from = 0f
        for (arc in arcs) {
            arc.size += (wish(arc, dance) / sum - arc.size) * ease
            val warm = if (arc.who == ALL) dance.heat.max() else if (arc.who < 0) 0f else dance.heat[arc.who]
            val lit = if (arc.who == ALL) dance.flash.max() else if (arc.who < 0) 0f else dance.flash[arc.who]
            arc.light = if (arc.who < 0) .16f else .3f + .22f * min(1f, warm) + .48f * lit
        }
        sum = 0f
        for (arc in arcs) sum += arc.size
        for (arc in arcs) {
            arc.size /= sum
            arc.from = from
            from += arc.size
        }
    }

    private fun wish(arc: Arc, dance: Dance) = when (arc.who) {
        ALL -> arc.share
        -1 -> arc.share * .4f
        else -> arc.share * .5f + .5f * dance.reign[arc.who]
    }

    /** Colours go round in the order of the mix, a little warmer at one end of every arc. */
    private fun ink() {
        var n = 0
        fun stop(at: Float, r: Float, g: Float, b: Float, light: Float) {
            stops[n++] = at
            stops[n++] = r
            stops[n++] = g
            stops[n++] = b
            stops[n++] = light
        }
        // Two far colours meet in grey. Brighten that point.
        fun seam(at: Float, x: Arc, y: Arc) {
            val a = x.tints[2]
            val b = y.tints[0]
            val top = max(a[0] + b[0], max(a[1] + b[1], a[2] + b[2])) / 235
            stop(at, (a[0] + b[0]) / top, (a[1] + b[1]) / top, (a[2] + b[2]) / top, (x.light + y.light) / 2)
        }
        if (arcs.isEmpty()) {
            stop(0f, 66f, 68f, 86f, .55f)
            stop(.5f, 40f, 42f, 56f, .55f)
            stop(1f, 66f, 68f, 86f, .55f)
        } else {
            seam(0f, arcs.last(), arcs.first())
            arcs.forEachIndexed { i, arc ->
                for (k in 0..2) arc.tints[k].let { stop(arc.from + arc.size * (.2f + .3f * k), it[0], it[1], it[2], arc.light) }
                if (i < arcs.lastIndex) seam(arc.from + arc.size * .9f + arcs[i + 1].size * .1f, arc, arcs[i + 1])
            }
            seam(1f, arcs.last(), arcs.first())
        }
        var k = 0
        for (step in 0 until POINTS) {
            // Zero is at the top, the points count from the right.
            val i = (step + POINTS * 3 / 4) % POINTS
            val at = step / POINTS.toFloat()
            while (k + 10 < n && stops[k + 5] <= at) k += 5
            val t = ((at - stops[k]) / (stops[k + 5] - stops[k]).coerceAtLeast(1e-6f)).coerceIn(0f, 1f)
            fun value(j: Int) = stops[k + j] + (stops[k + 5 + j] - stops[k + j]) * t
            val r = value(1)
            val g = value(2)
            val b = value(3)
            val light = value(4)
            val edge = argb(0f, r, g, b)
            for (strand in 0 until STRANDS) {
                val back = strand >= STRANDS / 2
                val main = strand % (STRANDS / 2) == EACH
                val v = 3 * (strand * POINTS + i)
                tints[v] = edge
                tints[v + 1] = argb(light * if (main) (if (back) .6f else .95f) else (if (back) .3f else .42f), r, g, b)
                tints[v + 2] = edge
            }
        }
    }

    private fun place(note: Dance.Note): Float {
        val arc = arcs.find { it.who == note.who } ?: return Dance.CIRCLE * (note.at - .25f)
        return Dance.CIRCLE * (arc.from + arc.size * note.at - .25f)
    }

    private fun shape(dance: Dance, size: Float) {
        push.fill(0f)
        open.fill(1f)
        for (note in dance.notes) {
            val a = place(note)
            val far = note.far
            val wider = note.open
            val gone = note.gone
            val reach = gone + 2.6f * note.kind.wide
            for (i in 0 until POINTS) {
                var d = abs(ANGLE[i] - a) % Dance.CIRCLE
                d = min(d, Dance.CIRCLE - d)
                if (d > reach) continue
                // The pluck parts into two waves, one runs left and the other one right.
                val one = (d - gone) / note.kind.wide
                val two = (d + gone) / note.kind.wide
                val near = (exp(-one * one) + exp(-two * two)) / 2
                push[i] += far * near
                open[i] *= 1 + wider * near
            }
        }
        val grown = 1 + .055f * dance.jump
        val loose = .75f + .95f * dance.stir
        val sway = .8f + .5f * dance.stir
        val bold = 1 + .7f * dance.flash.max()
        for (layer in 0..1) {
            val t = if (layer == 0) dance.phase else 2 - dance.phase * .73f
            for (i in 0 until POINTS) {
                val a = ANGLE[i]
                center[i] = push[i] + sway * (4 * sin(2 * a + t * .7f) + 6 * sin(3 * a - t) + 4 * cos((5 + layer) * a + t * 1.4f))
                span[i] = open[i] * loose * (11 * cos(3 * a + t * .75f) + 3 * sin(7 * a - t))
                bend[i] = loose * (5 * sin(4 * a + t) + 2 * cos(9 * a - t))
            }
            for (strand in -EACH..EACH) {
                val u = strand / EACH.toFloat()
                // A soft edge on both sides stands for the line, never thinner than a pixel.
                val half = bold * if (strand == 0) 1.7f else max(.85f, 400 / size)
                var v = 6 * POINTS * (layer * (2 * EACH + 1) + strand + EACH)
                for (i in 0 until POINTS) {
                    // Softly limit the largest peaks to keep both the names and the edges clear.
                    val offset = center[i] + u * span[i] + u * u * bend[i]
                    val radius = grown * (150 + offset / sqrt(1 + offset * offset / if (offset > 0) 2300 else 1500))
                    for (edge in -1..1) {
                        places[v++] = COS[i] * (radius + edge * half)
                        places[v++] = SIN[i] * (radius + edge * half)
                    }
                }
            }
        }
    }

    fun draw(canvas: Canvas, x: Float, y: Float, size: Float, dance: Dance) {
        settle(dance)
        ink()
        shape(dance, size)
        // The graphics processor takes a mesh since Android 10.
        if (canvas.isHardwareAccelerated && Build.VERSION.SDK_INT < 29) {
            val image = sheet ?: createBitmap(360, 360).also { sheet = it }
            image.eraseColor(0)
            paint(Canvas(image), 180f, 180f, 360f, dance)
            canvas.drawBitmap(image, null, RectF(x - size / 2, y - size / 2, x + size / 2, y + size / 2), Paint(Paint.FILTER_BITMAP_FLAG))
        } else paint(canvas, x, y, size, dance)
    }

    private fun paint(canvas: Canvas, x: Float, y: Float, size: Float, dance: Dance) = canvas.withTranslation(x, y) {
        scale(size / 400, size / 400)
        for (arc in arcs) {
            if (arc.who < 0) continue
            val part = if (arc.who == ALL) 1f / arcs.size else .15f + .85f * dance.reign[arc.who]
            arc.halo.alpha = (255 * min(1f, arc.light * part)).toInt()
            drawCircle(0f, 0f, 200f, arc.halo)
        }
        drawVertices(Canvas.VertexMode.TRIANGLES, places.size, places, 0, null, 0, tints, 0, MESH, 0, MESH.size, threads)
        val grown = 1 + .055f * dance.jump
        for (note in dance.notes) {
            val light = note.light
            if (light < .03f || arcs.isEmpty()) continue
            val a = place(note)
            val near = grown * (150 + note.far * .6f)
            val radius = 20 + 45 * note.kind.spark * note.strength
            val arc = arcs.find { it.who == note.who } ?: arcs.last { (a / Dance.CIRCLE + .25f).mod(1f) >= it.from || it.from == 0f }
            arc.spark.alpha = (255 * min(1f, light * 1.15f)).toInt()
            withTranslation(cos(a) * near, sin(a) * near) {
                scale(radius, radius)
                drawCircle(0f, 0f, 1f, arc.spark)
            }
        }
    }

    companion object {
        private const val ALL = Dance.PLAYERS           // instead of a player: the whole ring
        private const val POINTS = 192
        private const val EACH = 6                      // strands on either side of the main one
        private const val STRANDS = 2 * (2 * EACH + 1)  // two layers
        private val ANGLE = FloatArray(POINTS) { it * Dance.CIRCLE / POINTS }
        private val COS = FloatArray(POINTS) { cos(ANGLE[it]) }
        private val SIN = FloatArray(POINTS) { sin(ANGLE[it]) }

        // How the light falls off from the middle: the glow of the ring and the light of a note.
        private val HALO = arrayOf(floatArrayOf(0f, 0f), floatArrayOf(.48f, .03f), floatArrayOf(.64f, .1f), floatArrayOf(.78f, .36f), floatArrayOf(.88f, .13f), floatArrayOf(1f, 0f))
        private val SPARK = arrayOf(floatArrayOf(0f, 1f), floatArrayOf(.14f, .75f), floatArrayOf(.35f, .26f), floatArrayOf(.7f, .06f), floatArrayOf(1f, 0f))

        // Outer edge, line and inner edge at every point: two strips of triangles for each strand.
        private val MESH = ShortArray(STRANDS * POINTS * 12).also { out ->
            var n = 0
            for (strand in 0 until STRANDS) for (i in 0 until POINTS) for (side in 0..1) {
                val a = 3 * (strand * POINTS + i) + side
                val b = 3 * (strand * POINTS + (i + 1) % POINTS) + side
                for (corner in intArrayOf(a, a + 1, b, b, a + 1, b + 1)) out[n++] = corner.toShort()
            }
        }
    }
}
