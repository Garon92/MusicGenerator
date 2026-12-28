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
import androidx.compose.foundation.gestures.horizontalDrag
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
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
import androidx.compose.runtime.mutableIntStateOf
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
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.model.Tuning
import kotlin.math.abs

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
            .padding(horizontal = if (dot == null) 16.dp else 14.dp, vertical = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.Center,
    ) {
        if (dot != null) {
            // Reserve the same space in both states so a tap cannot reflow the row.
            Box(Modifier.size(16.dp), contentAlignment = Alignment.Center) {
                if (on) Icon(Icons.Check, null, Modifier.size(16.dp), tint = front)
                else Box(Modifier.size(9.dp).background(dot, CircleShape))
            }
            Spacer(Modifier.width(4.dp))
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
    var held by remember(tuning.mix.size) { mutableIntStateOf(-1) }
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
                    val original = now
                    fun move(x: Float) = change(original.moveBorder(best, (x - down.position.x) / size.width))
                    move(slop.position.x)
                    horizontalDrag(slop.id) {
                        move(it.position.x)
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

@Composable
fun Track(
    value: Float, name: String, onChange: (Float) -> Unit, modifier: Modifier = Modifier,
    color: Color,
) {
    val change by rememberUpdatedState(onChange)
    val shown by animateFloatAsState(value, label = "track")
    Canvas(
        modifier.fillMaxWidth().height(48.dp)
            .pointerInput(Unit) {
                val pad = 12.dp.toPx()
                fun at(x: Float) = ((x - pad) / (size.width - 2 * pad).coerceAtLeast(1f)).coerceIn(0f, 1f)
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
        drawRoundRect(color, Offset(0f, y - h / 2), Size(x, h), CornerRadius(h / 2))
        drawCircle(Ink.paper, 10.dp.toPx(), Offset(x, y))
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
