package cz.garon.musicgenerator.ui

import android.graphics.Matrix
import android.graphics.Paint
import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.LinearEasing
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.runtime.Composable
import androidx.compose.runtime.Stable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.drawIntoCanvas
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.toArgb
import androidx.core.graphics.withMatrix
import kotlin.math.PI
import kotlin.math.acos
import kotlin.math.max
import kotlin.math.min
import kotlin.math.pow
import kotlin.math.sin
import kotlin.math.cos
import kotlin.math.sqrt

/** A small neon die. The web draws the same one (docs/player/dice.js). */
@Stable
internal class Die {
    private var from = rest(3)
    private var to = from
    private var colors by mutableStateOf(NEUTRAL)
    private val time = Animatable(1f)

    /** Shows as many pips as there are genres, in their colours. */
    suspend fun roll(shades: List<Color>, still: Boolean) {
        from = to
        to = rest(shades.size.coerceIn(1, 6))
        colors = List(3) { shades[it % shades.size].toArgb() }
        time.snapTo(if (still) 1f else 0f)
        time.animateTo(1f, tween(820, easing = LinearEasing))
    }

    @Composable
    fun Picture(modifier: Modifier) = Canvas(modifier) { drawIntoCanvas { draw(it.nativeCanvas, size.minDimension) } }

    private fun draw(canvas: android.graphics.Canvas, size: Float) {
        val t = time.value
        val ease = 1 - (1 - t).pow(3)
        val pose = about(1f, .35f, .5f, ease * 4 * PI.toFloat()) * from.towards(to, ease)
        val hop = if (t < .6f) sin(PI.toFloat() * t / .6f) else .2f * sin(PI.toFloat() * (t - .6f) / .4f)
        val scale = size * .232f
        for (face in FACES) {
            val n = pose.turn(face.normal)
            if (n[2] < .03f) continue
            val u = pose.turn(face.side)
            val v = pose.turn(face.down)
            val color = colors[if (face.number == 1 || face.number == 6) 0 else if (face.number == 2 || face.number == 5) 1 else 2]
            matrix.setValues(floatArrayOf(
                u[0] * scale, v[0] * scale, size / 2 + n[0] * scale,
                -u[1] * scale, -v[1] * scale, size * (.53f - .15f * hop) - n[1] * scale,
                0f, 0f, 1f,
            ))
            canvas.withMatrix(matrix) {
                paint.style = Paint.Style.FILL
                fun plate(tint: Int, alpha: Float) {
                    paint.color = tint
                    paint.alpha = (alpha * 255).toInt()
                    drawRoundRect(-.93f, -.93f, .93f, .93f, .34f, .34f, paint)
                }
                plate(BODY, 1f)
                plate(color, .1f + .2f * max(0f, .75f * n[1] + .35f * n[2]))
                paint.style = Paint.Style.STROKE
                for ((width, alpha) in EDGE) {
                    paint.strokeWidth = width
                    plate(color, alpha)
                }
                paint.style = Paint.Style.FILL
                for ((x, y) in PIPS[face.number - 1]) {
                    paint.color = color
                    paint.alpha = 56
                    drawCircle(x, y, .3f, paint)
                    paint.color = -1
                    drawCircle(x, y, .185f, paint)
                }
            }
        }
    }

    private val matrix = Matrix()
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)

    /** A turn in space. */
    private class Turn(val w: Float, val x: Float, val y: Float, val z: Float) {
        operator fun times(o: Turn) = Turn(
            w * o.w - x * o.x - y * o.y - z * o.z, w * o.x + x * o.w + y * o.z - z * o.y,
            w * o.y - x * o.z + y * o.w + z * o.x, w * o.z + x * o.y - y * o.x + z * o.w,
        )

        fun turn(v: FloatArray): FloatArray {
            val (a, b, c) = v
            val p = 2 * (y * c - z * b)
            val q = 2 * (z * a - x * c)
            val r = 2 * (x * b - y * a)
            return floatArrayOf(a + w * p + y * r - z * q, b + w * q + z * p - x * r, c + w * r + x * q - y * p)
        }

        fun towards(o: Turn, t: Float): Turn {
            val dot = w * o.w + x * o.x + y * o.y + z * o.z
            val angle = acos(min(1f, kotlin.math.abs(dot)))
            val near = angle < .001f
            val p = if (near) 1 - t else sin((1 - t) * angle) / sin(angle)
            val q = (if (near) t else sin(t * angle) / sin(angle)) * if (dot < 0) -1 else 1
            return Turn(p * w + q * o.w, p * x + q * o.x, p * y + q * o.y, p * z + q * o.z)
        }
    }

    /** [side] and [down] = the edges, [up] = the turn that brings the face to the top. */
    private class Face(val number: Int, val normal: FloatArray, val side: FloatArray, val down: FloatArray, val up: Turn)

    private companion object {
        const val BODY = 0xFF12121C.toInt()
        val NEUTRAL = listOf(0xFFFF51AB.toInt(), 0xFF9D74FF.toInt(), 0xFF35DCFF.toInt())
        val EDGE = listOf(.42f to .13f, .24f to .32f, .115f to 1f)
        val PIPS = listOf(
            listOf(0f to 0f),
            listOf(-.42f to -.42f, .42f to .42f),
            listOf(-.46f to -.46f, 0f to 0f, .46f to .46f),
            listOf(-.42f to -.42f, .42f to -.42f, -.42f to .42f, .42f to .42f),
            listOf(-.46f to -.46f, .46f to -.46f, 0f to 0f, -.46f to .46f, .46f to .46f),
            listOf(-.4f to -.5f, -.4f to 0f, -.4f to .5f, .4f to -.5f, .4f to 0f, .4f to .5f),
        )
        val HALF = sqrt(.5f)
        val FACES = listOf(
            Face(1, floatArrayOf(0f, 1f, 0f), floatArrayOf(1f, 0f, 0f), floatArrayOf(0f, 0f, 1f), Turn(1f, 0f, 0f, 0f)),
            Face(6, floatArrayOf(0f, -1f, 0f), floatArrayOf(1f, 0f, 0f), floatArrayOf(0f, 0f, -1f), Turn(0f, 1f, 0f, 0f)),
            Face(2, floatArrayOf(0f, 0f, 1f), floatArrayOf(1f, 0f, 0f), floatArrayOf(0f, -1f, 0f), Turn(HALF, -HALF, 0f, 0f)),
            Face(5, floatArrayOf(0f, 0f, -1f), floatArrayOf(-1f, 0f, 0f), floatArrayOf(0f, -1f, 0f), Turn(HALF, HALF, 0f, 0f)),
            Face(3, floatArrayOf(1f, 0f, 0f), floatArrayOf(0f, 0f, -1f), floatArrayOf(0f, -1f, 0f), Turn(HALF, 0f, 0f, HALF)),
            Face(4, floatArrayOf(-1f, 0f, 0f), floatArrayOf(0f, 0f, 1f), floatArrayOf(0f, -1f, 0f), Turn(HALF, 0f, 0f, -HALF)),
        )

        fun about(x: Float, y: Float, z: Float, angle: Float): Turn {
            val s = sin(angle / 2) / sqrt(x * x + y * y + z * z)
            return Turn(cos(angle / 2), x * s, y * s, z * s)
        }

        // We look at it from above and a little from the side.
        val VIEW = about(1f, 0f, 0f, .62f) * about(0f, 1f, 0f, -.7f)
        fun rest(number: Int) = VIEW * FACES.first { it.number == number }.up
    }
}
