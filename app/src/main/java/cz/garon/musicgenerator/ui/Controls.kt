package cz.garon.musicgenerator.ui

import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.gestures.awaitHorizontalTouchSlopOrCancellation
import androidx.compose.foundation.gestures.detectHorizontalDragGestures
import androidx.compose.foundation.gestures.horizontalDrag
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.ProgressBarRangeInfo
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.progressBarRangeInfo
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.setProgress
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.model.Tuning
import kotlin.math.abs
import kotlin.math.roundToInt

@Composable
fun RoundButton(icon: ImageVector, label: String, onClick: () -> Unit, modifier: Modifier = Modifier, size: Dp = 52.dp, tint: Color = Ink.paper, fill: Color = Color.Transparent, badge: Boolean = false) {
    Box(
        modifier.size(size).clip(CircleShape).background(fill)
            .clickable(role = Role.Button, onClickLabel = label, onClick = onClick)
            .semantics { contentDescription = label },
        contentAlignment = Alignment.Center,
    ) {
        Icon(icon, null, Modifier.size(size * 0.48f), tint = tint)
        if (badge) Box(Modifier.align(Alignment.TopEnd).padding(size * 0.22f).size(7.dp).background(MaterialTheme.colorScheme.primary, CircleShape))
    }
}

/** A pill that is on or off. */
@Composable
fun Pill(text: String, on: Boolean, onClick: () -> Unit, modifier: Modifier = Modifier, color: Color = Ink.paper, dot: Color? = null, enabled: Boolean = true) {
    val back by animateColorAsState(if (on) color else Ink.raised, label = "pill")
    val front = if (on) Ink.night else if (enabled) Ink.paper else Ink.faint
    Row(
        modifier.heightIn(min = 44.dp).clip(RoundedCornerShape(22.dp)).background(back)
            .toggleable(on, enabled = enabled, role = Role.Checkbox) { onClick() }
            .padding(horizontal = 16.dp, vertical = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.Center,
    ) {
        if (dot != null && !on) {
            Box(Modifier.size(9.dp).background(dot, CircleShape))
            Spacer(Modifier.width(9.dp))
        }
        Text(text, color = front, style = MaterialTheme.typography.labelLarge, maxLines = 1, overflow = TextOverflow.Ellipsis)
    }
}

@Composable
fun Action(text: String, onClick: () -> Unit, modifier: Modifier = Modifier, icon: ImageVector? = null, strong: Boolean = false) {
    Row(
        modifier.heightIn(min = 48.dp).clip(RoundedCornerShape(24.dp))
            .then(if (strong) Modifier.background(Ink.paper) else Modifier.border(BorderStroke(1.dp, Ink.line), RoundedCornerShape(24.dp)))
            .clickable(role = Role.Button, onClick = onClick).padding(horizontal = 18.dp, vertical = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.Center,
    ) {
        val c = if (strong) Ink.night else Ink.paper
        if (icon != null) {
            Icon(icon, null, Modifier.size(20.dp), tint = c)
            Spacer(Modifier.width(10.dp))
        }
        Text(text, color = c, style = MaterialTheme.typography.labelLarge)
    }
}

/** The proportions of the mix as one bar; the borders between the colours can be dragged. */
@Composable
fun MixBar(tuning: Tuning, color: (String) -> Color, name: @Composable (String) -> String, onChange: (Tuning) -> Unit, modifier: Modifier = Modifier) {
    val now by rememberUpdatedState(tuning)
    val change by rememberUpdatedState(onChange)
    val haptic = LocalHapticFeedback.current
    val percents = tuning.percents()
    var held by remember { mutableStateOf(-1) }
    Row(
        modifier.fillMaxWidth().height(52.dp).clip(RoundedCornerShape(18.dp))
            .pointerInput(tuning.mix.size) {
                awaitEachGesture {
                    val down = awaitFirstDown(requireUnconsumed = false)
                    // The nearest border answers, so there is no need to aim.
                    val slop = awaitHorizontalTouchSlopOrCancellation(down.id) { c, _ -> c.consume() } ?: return@awaitEachGesture
                    var sum = 0f
                    var best = -1
                    var gap = Float.MAX_VALUE
                    now.mix.dropLast(1).forEachIndexed { i, s ->
                        sum += s.weight
                        val d = abs(sum * size.width - down.position.x)
                        if (d < gap) {
                            gap = d
                            best = i
                        }
                    }
                    if (best < 0) return@awaitEachGesture
                    held = best
                    haptic.performHapticFeedback(HapticFeedbackType.GestureThresholdActivate)
                    var x = slop.position.x
                    horizontalDrag(slop.id) {
                        val d = it.position.x - x
                        x = it.position.x
                        change(now.moveBorder(best, d / size.width))
                        it.consume()
                    }
                    held = -1
                }
            },
        horizontalArrangement = Arrangement.spacedBy(3.dp),
    ) {
        tuning.mix.forEachIndexed { i, s ->
            val label = name(s.style)
            val c = color(s.style)
            val share = stringResource(R.string.share_of, "${percents[i]} %")
            Box(
                Modifier.weight(s.weight.coerceAtLeast(0.02f)).fillMaxSize().clip(RoundedCornerShape(5.dp))
                    .background(Brush.verticalGradient(listOf(c, c.copy(alpha = 0.82f))))
                    .semantics {
                        contentDescription = label
                        stateDescription = share
                        progressBarRangeInfo = ProgressBarRangeInfo(s.weight, 0f..1f)
                        setProgress { v ->
                            change(now.withShare(s.style, v))
                            true
                        }
                    },
                contentAlignment = Alignment.Center,
            ) {
                if (s.weight > 0.11f) Text("${percents[i]} %", color = Ink.night, style = MaterialTheme.typography.labelLarge, maxLines = 1, softWrap = false)
                if (i < tuning.mix.size - 1) Box(Modifier.align(Alignment.CenterEnd).padding(end = 5.dp).size(width = 3.dp, height = if (held == i) 30.dp else 18.dp).background(Ink.night.copy(alpha = 0.55f), CircleShape))
            }
        }
    }
}

/** Tempo as a ruler that slides under a needle. */
@Composable
fun TempoRuler(bpm: Float, auto: Boolean, onChange: (Int) -> Unit, modifier: Modifier = Modifier) {
    val change by rememberUpdatedState(onChange)
    val shown by animateFloatAsState(bpm, label = "tempo")
    val current by rememberUpdatedState(bpm)
    val haptic = LocalHapticFeedback.current
    val accent = MaterialTheme.colorScheme.primary
    val said = stringResource(R.string.tempo_value, bpm.roundToInt())
    val name = stringResource(R.string.tempo)
    Box(
        modifier.height(60.dp).pointerInput(Unit) {
            var value = 0f
            var last = 0
            detectHorizontalDragGestures(onDragStart = {
                value = current
                last = value.roundToInt()
            }) { c, d ->
                c.consume()
                value = (value - d / 5.dp.toPx()).coerceIn(Tuning.MIN_BPM.toFloat(), Tuning.MAX_BPM.toFloat())
                val whole = value.roundToInt()
                if (whole != last) {
                    last = whole
                    haptic.performHapticFeedback(HapticFeedbackType.SegmentFrequentTick)
                    change(whole)
                }
            }
        }.semantics {
            contentDescription = name
            stateDescription = said
            progressBarRangeInfo = ProgressBarRangeInfo(bpm, Tuning.MIN_BPM.toFloat()..Tuning.MAX_BPM.toFloat())
            setProgress { v ->
                change(v.roundToInt().coerceIn(Tuning.MIN_BPM, Tuning.MAX_BPM))
                true
            }
        },
        contentAlignment = Alignment.TopCenter,
    ) {
        Canvas(Modifier.fillMaxSize()) {
            val step = 5.dp.toPx()
            val mid = size.width / 2
            val from = (shown - mid / step).toInt() - 1
            val to = (shown + mid / step).toInt() + 1
            for (v in from.coerceAtLeast(Tuning.MIN_BPM)..to.coerceAtMost(Tuning.MAX_BPM)) {
                val x = mid + (v - shown) * step
                val far = 1f - abs(x - mid) / mid
                val tall = v % 10 == 0
                val h = (if (tall) 13 else if (v % 5 == 0) 9 else 5).dp.toPx()
                drawLine(Ink.paper, Offset(x, size.height - h), Offset(x, size.height), 1.5.dp.toPx(), StrokeCap.Round, alpha = far.coerceIn(0f, 1f) * if (tall) 0.6f else 0.34f)
            }
            drawLine(if (auto) Ink.paper else accent, Offset(mid, size.height - 19.dp.toPx()), Offset(mid, size.height), 3.dp.toPx(), StrokeCap.Round)
        }
        Row(verticalAlignment = Alignment.Bottom) {
            Text("${bpm.roundToInt()}", color = Ink.paper, fontFamily = Loud, fontWeight = FontWeight.Medium, fontSize = 22.sp)
            Text(" " + stringResource(R.string.bpm), Modifier.padding(bottom = 3.dp), color = Ink.quiet, style = MaterialTheme.typography.labelMedium)
        }
    }
}

/** A slider with "Auto": the value the engine picks is shown, and touching it takes over. */
@Composable
fun DialRow(title: String, low: String, high: String, value: Float?, automatic: Float, onChange: (Float?) -> Unit, modifier: Modifier = Modifier) {
    val auto = value == null
    Column(modifier.fillMaxWidth()) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text(title, Modifier.weight(1f), style = MaterialTheme.typography.titleSmall, color = Ink.paper)
            AutoChip(auto) { onChange(if (auto) automatic else null) }
        }
        Track(value ?: automatic, auto, title, onChange = { onChange(it) })
        Row(Modifier.fillMaxWidth().padding(top = 2.dp)) {
            Text(low, Modifier.weight(1f), style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
            Text(high, style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
        }
    }
}

@Composable
fun AutoChip(on: Boolean, onClick: () -> Unit) {
    val label = stringResource(R.string.auto)
    Box(
        Modifier.heightIn(min = 40.dp).clip(RoundedCornerShape(20.dp)).toggleable(on, role = Role.Checkbox) { onClick() }.padding(vertical = 5.dp),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            label,
            Modifier.border(1.dp, if (on) Color.Transparent else Ink.line, RoundedCornerShape(16.dp)).background(if (on) Ink.raised else Color.Transparent, RoundedCornerShape(16.dp)).padding(horizontal = 14.dp, vertical = 5.dp),
            color = if (on) Ink.paper else Ink.faint, style = MaterialTheme.typography.labelMedium,
        )
    }
}

@Composable
fun Track(
    value: Float, dim: Boolean, name: String, onChange: (Float) -> Unit, modifier: Modifier = Modifier,
    color: Color = MaterialTheme.colorScheme.primary, unity: Float? = null,
) {
    val change by rememberUpdatedState(onChange)
    val shown by animateFloatAsState(value, label = "track")
    Canvas(
        modifier.fillMaxWidth().height(40.dp)
            .pointerInput(Unit) {
                val pad = 12.dp.toPx()
                fun at(x: Float) = ((x - pad) / (size.width - 2 * pad)).coerceIn(0f, 1f)
                awaitEachGesture {
                    val down = awaitFirstDown(requireUnconsumed = false)
                    val slop = awaitHorizontalTouchSlopOrCancellation(down.id) { c, _ -> c.consume() }
                    if (slop == null) {
                        // A tap, not a scroll of the page: the finger went up where it came down.
                        val up = currentEvent.changes.firstOrNull { it.id == down.id }
                        if (up != null && !up.pressed && !up.isConsumed && (up.position - down.position).getDistance() < viewConfiguration.touchSlop) change(at(up.position.x))
                        return@awaitEachGesture
                    }
                    change(at(slop.position.x))
                    horizontalDrag(slop.id) {
                        change(at(it.position.x))
                        it.consume()
                    }
                }
            }
            .semantics {
                contentDescription = name
                progressBarRangeInfo = ProgressBarRangeInfo(value, 0f..1f)
                setProgress { v ->
                    change(v.coerceIn(0f, 1f))
                    true
                }
            },
    ) {
        val pad = 12.dp.toPx()
        val y = size.height / 2
        val h = 6.dp.toPx()
        val x = pad + (size.width - 2 * pad) * shown
        drawRoundRect(Ink.raised, Offset(0f, y - h / 2), Size(size.width, h), CornerRadius(h / 2))
        drawRoundRect(if (dim) Ink.faint.copy(alpha = 0.5f) else color, Offset(0f, y - h / 2), Size(x, h), CornerRadius(h / 2))
        if (unity != null) {
            val ref = pad + (size.width - 2 * pad) * unity
            drawLine(Ink.paper, Offset(ref, y - h), Offset(ref, y + h), 2.dp.toPx())
        }
        drawCircle(if (dim) Ink.sheet else Ink.paper, (if (dim) 8 else 11).dp.toPx(), Offset(x, y))
        if (dim) drawCircle(Ink.quiet, 8.dp.toPx(), Offset(x, y), style = androidx.compose.ui.graphics.drawscope.Stroke(2.dp.toPx()))
    }
}

@Composable
fun SectionTitle(text: String, modifier: Modifier = Modifier, trailing: @Composable RowScope.() -> Unit = {}) {
    Row(modifier.fillMaxWidth().padding(top = 18.dp, bottom = 8.dp), verticalAlignment = Alignment.CenterVertically) {
        Text(text, Modifier.weight(1f), style = MaterialTheme.typography.titleMedium, color = Ink.paper)
        trailing()
    }
}

/** Colours of a mix as a small strip. */
@Composable
fun Strip(colors: List<Pair<Color, Float>>, modifier: Modifier = Modifier) {
    Canvas(modifier.clip(RoundedCornerShape(50))) {
        var y = 0f
        colors.forEach { (c, w) ->
            drawRect(c, Offset(0f, y * size.height), Size(size.width, w * size.height + 1f))
            y += w
        }
    }
}
