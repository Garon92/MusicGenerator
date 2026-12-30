package cz.garon.musicgenerator.ui

import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.gestures.awaitHorizontalTouchSlopOrCancellation
import androidx.compose.foundation.gestures.horizontalDrag
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawWithCache
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.semantics.ProgressBarRangeInfo
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.disabled
import androidx.compose.ui.semantics.progressBarRangeInfo
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.setProgress
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import cz.garon.musicgenerator.model.SongMap
import kotlin.math.abs
import kotlin.math.max
import kotlin.math.sin
import kotlin.math.sqrt

/**
 * The time line as the shape of the piece: quiet intro, verses, high choruses, in the colour of whoever plays there.
 * The web draws the same (docs/player/wave.js). [colors] = the genres with their shares, for pieces where nobody can say who
 * plays what, [genres] = the colours of the genres by their places in the engine, [onDone] = the finger is up.
 */
@Composable
internal fun Wave(
    map: SongMap?, value: () -> Float, name: String, spoken: String, colors: List<Pair<Color, Float>>, genres: (List<Int>) -> List<Color>, tall: Dp, onChange: (Float) -> Unit, onDone: () -> Unit,
    enabled: Boolean,
) {
    val change by rememberUpdatedState(onChange)
    val done by rememberUpdatedState(onDone)
    Spacer(
        Modifier.fillMaxWidth().height(tall)
            .pointerInput(enabled) {
                if (!enabled) return@pointerInput
                fun at(x: Float) = (x / size.width.coerceAtLeast(1)).coerceIn(0f, 1f)
                awaitEachGesture {
                    val down = awaitFirstDown(requireUnconsumed = false)
                    val slop = awaitHorizontalTouchSlopOrCancellation(down.id) { c, _ -> c.consume() }
                    if (slop == null) {
                        // A tap, not a scroll of the page: the finger went up where it came down.
                        val up = currentEvent.changes.firstOrNull { it.id == down.id }
                        if (up == null || up.pressed || up.isConsumed || (up.position - down.position).getDistance() >= viewConfiguration.touchSlop) return@awaitEachGesture
                        change(at(up.position.x))
                    } else {
                        change(at(slop.position.x))
                        horizontalDrag(slop.id) {
                            change(at(it.position.x))
                            it.consume()
                        }
                    }
                    done()
                }
            }
            .semantics {
                contentDescription = name
                stateDescription = spoken
                progressBarRangeInfo = ProgressBarRangeInfo(value(), 0f..1f)
                if (enabled) setProgress { v ->
                    change(v.coerceIn(0f, 1f))
                    done()
                    true
                } else disabled()
            }
            .drawWithCache {
                val step = 5.dp.toPx()
                val stick = 3.dp.toPx()
                val count = ((size.width + step - stick) / step).toInt().coerceAtLeast(1)
                val heights = map?.levels(count)?.map { max(stick, it * size.height) }
                val ink = colors.ink(size.width)
                val tints = map?.tints(count, genres)?.map { it?.let(::SolidColor) }
                val lead = colors.maxByOrNull { it.second }?.first ?: Ink.unlit
                onDrawBehind {
                    val at = value()
                    for (k in 0 until count) {
                        val high = heights?.get(k) ?: stick
                        val tint = tints?.get(k)
                        drawRoundRect(
                            tint ?: ink, Offset(k * step, (size.height - high) / 2), Size(stick, high), CornerRadius(stick / 2),
                            alpha = if (heights == null) 0.2f else if (k < (at * count).toInt()) 1f else if (tint != null) 0.42f else 0.3f,
                        )
                    }
                    if (!enabled) return@onDrawBehind
                    val x = at * (size.width - stick)
                    val glow = Brush.horizontalGradient(listOf(Color.Transparent, lead.copy(alpha = 0.5f), Color.Transparent), x - 3 * stick, x + 4 * stick)
                    drawRect(glow, Offset(x - 3 * stick, 0f), Size(7 * stick, size.height))
                    drawRoundRect(Color.White, Offset(x, 0f), Size(stick, size.height), CornerRadius(stick / 2))
                }
            },
    )
}

/** Every genre colours a part as long as its share. */
private fun List<Pair<Color, Float>>.ink(width: Float): Brush {
    if (isEmpty()) return SolidColor(Ink.unlit)
    var from = 0f
    val stops = flatMap { (color, share) ->
        val start = from
        from += share
        listOf(0.3f, 0.7f).map { (start + share * it).coerceAtMost(1f) to color }
    }
    return Brush.horizontalGradient(*stops.toTypedArray(), startX = 0f, endX = width)
}

/** Whose every stick is. Those who play together take turns. */
private fun SongMap.tints(count: Int, genres: (List<Int>) -> List<Color>): List<Color?> {
    val casts = bars.map { it.cast }.distinct().associateWith(genres)
    return List(count) { k ->
        val bar = bars[barAt((durationMs * (k + 0.5f) / count).toLong())]
        bar.owners.takeIf { it.isNotEmpty() }?.let { casts.getValue(bar.cast)[bar.cast.indexOf(it[k % it.size])] }
    }
}

/** Heights of the sticks from the intensity of the sections and the density of the notes, as in the song map. */
private fun SongMap.levels(count: Int): FloatArray {
    val top = bars.maxOf { it.activity }.coerceAtLeast(0.01f)
    val high = bars.map { 0.06f + 0.5f * it.energy + 0.44f * sqrt(it.activity / top) }
    val length = durationMs / count.toFloat()
    val seconds = durationMs / 1000f
    return FloatArray(count) { k ->
        val from = length * k
        val to = from + length
        var sum = 0f
        var j = barAt(from.toLong())
        while (j < bars.size && time(j) < to) {
            sum += high[j] * (minOf(time(j + 1).toFloat(), to) - maxOf(time(j).toFloat(), from)).coerceAtLeast(0f)
            j++
        }
        // A little grain, so that equal bars do not look like a fence.
        sum / length * (0.8f + 0.2f * abs(sin(k * 12.9898f + seconds)))
    }
}
