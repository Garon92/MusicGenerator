package cz.garon.musicgenerator.ui

import androidx.compose.foundation.Canvas
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.Stable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.runtime.withFrameNanos
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.BlendMode
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.withTransform
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.unit.dp
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Tuning
import kotlin.math.PI
import kotlin.math.cos
import kotlin.math.exp
import kotlin.math.max
import kotlin.math.sin

/** Follows the music frame by frame: smooth levels of the parts for the picture, slower facts for the texts. */
@Stable
class Pulse {
    val now = Now()
    val level = FloatArray(Now.PARTS)
    val hit = FloatArray(Now.PARTS)
    var low = 0f
    var turn = 0f                                   // grows with the music, one per beat
    var frame by mutableLongStateOf(0L)
    var alive by mutableStateOf(false)
    var bpm by mutableFloatStateOf(0f)
    var progress by mutableFloatStateOf(0f)
    var facts by mutableStateOf(Facts())
    var band by mutableStateOf<Band?>(null)
        private set
    data class Band(val sources: List<Int>, val assigned: List<Int>, val patches: List<Int>, val chord: String)
    private var last = 0L
    private var told = 0L

    data class Facts(val section: Char = ' ', val key: Int = 0, val mode: Int = 0, val patches: List<Int> = emptyList(), val morph: Float = 1f, val busy: Boolean = false, val metre: Int = 4)

    fun step(time: Long, playback: Playback, playing: Boolean, inspectBand: Boolean) {
        val dt = if (last == 0L) 0.016f else ((time - last) / 1e9f).coerceIn(0f, 0.1f)
        last = time
        val has = playback.now(now)
        alive = has
        val fall = exp(-dt * 5.5f)
        val rise = 1 - exp(-dt * 28f)
        for (i in level.indices) {
            val x = if (has && playing) (now.level(i) * 2.4f).coerceIn(0f, 1f) else 0f
            if (x > level[i] + 0.12f) hit[i] = max(hit[i], x)
            level[i] = if (x > level[i]) level[i] + (x - level[i]) * rise else max(x, level[i] * fall)
            hit[i] *= exp(-dt * 7f)
        }
        val b = if (has && playing) (now.low * 1.5f).coerceIn(0f, 1f) else 0f
        low = if (b > low) low + (b - low) * rise else max(b, low * exp(-dt * 6.5f))
        turn += dt * (if (has && playing) now.bpm / 60f else 0.25f)
        if (time - told > 180_000_000L) {
            told = time
            if (has) {
                bpm = now.bpm
                progress = ((now.pieceBar + now.phase) / now.pieceBars.coerceAtLeast(1)).coerceIn(0f, 1f)
                facts = Facts(now.section, now.key, now.mode, List(Now.PARTS) { now.patch(it) }, now.morph, playback.busy(), now.metre)
            }
            band = if (inspectBand && has) {
                Band(List(Now.ROLES, now::source), List(Now.ROLES, now::assigned), facts.patches, playback.chord())
            } else null
        }
        frame = time
    }
}

@Composable
fun rememberPulse(playback: Playback, playing: Boolean, still: Boolean, inspectBand: Boolean): Pulse {
    val pulse = remember { Pulse() }
    LaunchedEffect(playing, still, inspectBand) {
        while (true) {
            withFrameNanos { pulse.step(it, playback, playing, inspectBand) }
            // Nothing moves much while the music is quiet; the phone may rest between the pictures.
            if (still) kotlinx.coroutines.delay(500) else if (!playing) kotlinx.coroutines.delay(30)
        }
    }
    return pulse
}

private class Layer(val parts: IntArray, val role: Int, val radius: Float, val lobes: Int, val swing: Float, val spin: Float, val width: Float)

// Each group of instruments draws its own line around the names of the styles.
private val LAYERS = listOf(
    Layer(intArrayOf(Now.PAD), 7, 1.13f, 3, 0.115f, 0.055f, 2.2f),
    Layer(intArrayOf(Now.COMP, Now.COMP2, Now.STAB), 5, 1.03f, 5, 0.10f, -0.09f, 2.0f),
    Layer(intArrayOf(Now.ARP, Now.COUNTER), 8, 0.97f, 8, 0.075f, 0.14f, 1.6f),
    Layer(intArrayOf(Now.LEAD), 9, 1.0f, 4, 0.16f, 0.19f, 2.6f),
    Layer(intArrayOf(Now.BASS, Now.TIMPANI), 4, 0.88f, 2, 0.09f, -0.05f, 3.4f),
)

/** The moving picture behind the player: a wreath of lines, one for each part, in the colour of the style that plays it. */
@Composable
fun Aura(pulse: Pulse, tuning: Tuning, colorOf: (Int) -> Color?, colors: List<Pair<Color, Float>>, center: Offset, radius: Float, modifier: Modifier = Modifier) {
    val path = remember { Path() }
    val glows = remember(colors) { colors.map { (c, _) -> Brush.radialGradient(listOf(c.copy(alpha = 0.55f), c.copy(alpha = 0.16f), Color.Transparent), Offset.Zero, 1f) } }
    val main = colors.maxBy { it.second }.first
    val shown = remember { Array(LAYERS.size) { colors[it % colors.size].first } }
    Canvas(modifier.clearAndSetSemantics { }) {
        pulse.frame                                     // redraws, but composes nothing
        if (radius <= 0f) return@Canvas
        val t = pulse.turn
        glows.forEachIndexed { i, brush ->
            val w = colors[i].second
            val a = t * 0.045f + i * 2.4f
            val x = center.x + cos(a) * size.width * 0.30f
            val y = center.y + sin(a * 0.8f) * radius * 0.7f
            val r = radius * (1.15f + 0.9f * w) * (1f + 0.16f * pulse.low)
            withTransform({
                translate(x, y)
                scale(r, r, Offset.Zero)
            }) { drawCircle(brush, 1f, Offset.Zero, alpha = (0.34f + 0.3f * pulse.low) * (0.45f + 0.55f * w), blendMode = BlendMode.Plus) }
        }
        val beat = 1f + 0.035f * pulse.hit[Now.KICK]
        LAYERS.forEachIndexed { i, l ->
            val level = l.parts.maxOf { pulse.level[it] }
            val want = colorOf(l.role) ?: colors[i % colors.size].first
            shown[i] = lerp(shown[i], want, 0.06f)
            wreath(path, l, level, t, center, radius * beat, shown[i])
        }
        ticks(pulse, center, radius * 1.32f, colorOf(0) ?: main)
    }
}

private fun DrawScope.wreath(path: Path, l: Layer, level: Float, t: Float, c: Offset, radius: Float, color: Color) {
    path.rewind()
    val spin = t * l.spin * 2f
    val amp = radius * l.swing * (0.28f + 1.15f * level)
    val base = radius * l.radius
    val n = 120
    for (k in 0..n) {
        val a = k * 2f * PI.toFloat() / n
        val wave = 0.62f * sin(l.lobes * a + spin * 3f) + 0.38f * sin((l.lobes + 1) * a - spin * 4.3f + l.lobes)
        val r = base + amp * wave
        val x = c.x + r * cos(a)
        val y = c.y + r * sin(a)
        if (k == 0) path.moveTo(x, y) else path.lineTo(x, y)
    }
    path.close()
    val w = l.width.dp.toPx()
    val join = StrokeJoin.Round
    drawPath(path, color, alpha = 0.05f + 0.13f * level, style = Stroke(w * 9f, join = join), blendMode = BlendMode.Plus)
    drawPath(path, color, alpha = 0.08f + 0.22f * level, style = Stroke(w * 3.6f, join = join), blendMode = BlendMode.Plus)
    drawPath(path, lerp(color, Color.White, 0.25f + 0.35f * level), alpha = 0.30f + 0.68f * level, style = Stroke(w * (0.6f + 0.6f * level), join = join))
}

/** Drums: a clock of sixteenths; the hand goes round once a bar and the strokes jump where a drum sounds. */
private fun DrawScope.ticks(pulse: Pulse, c: Offset, radius: Float, color: Color) {
    val beats = if (pulse.alive) max(1, (pulse.now.beats * 4).toInt()) else 16
    val phase = if (pulse.alive) pulse.now.phase * beats else 0f
    for (k in 0 until beats) {
        val a = (k.toFloat() / beats) * 2f * PI.toFloat() - PI.toFloat() / 2
        val since = ((phase - k) + beats) % beats
        val fresh = if (pulse.alive) exp(-since * 0.55f) else 0f
        val strong = k % 4 == 0
        val jump = when {
            strong -> pulse.hit[Now.KICK]
            k % 2 == 0 -> pulse.hit[Now.SNARE]
            else -> pulse.hit[Now.HATS]
        } * fresh
        val from = radius * (1f + 0.012f * fresh)
        val to = from + (if (strong) 7.dp else 4.dp).toPx() * (1f + 1.9f * jump)
        val dir = Offset(cos(a), sin(a))
        drawLine(lerp(color, Color.White, 0.4f), c + dir * from, c + dir * to, (if (strong) 2.6f else 1.8f).dp.toPx(), StrokeCap.Round, alpha = (if (strong) 0.36f else 0.20f) + 0.6f * fresh * (0.4f + 0.6f * jump))
    }
}
