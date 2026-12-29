package cz.garon.musicgenerator.ui

import androidx.compose.animation.animateColorAsState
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
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.semantics.ProgressBarRangeInfo
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.disabled
import androidx.compose.ui.semantics.progressBarRangeInfo
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.setProgress
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp

@Composable
fun RoundButton(
    icon: ImageVector, label: String, onClick: () -> Unit, modifier: Modifier = Modifier, size: Dp = 48.dp,
    tint: Color = Ink.paper, fill: Color = Color.Transparent, badge: Boolean = false, enabled: Boolean = true, picture: Dp = size * 0.46f,
) {
    Box(
        modifier.size(size).clip(CircleShape).background(fill)
            .clickable(enabled = enabled, role = Role.Button, onClickLabel = label, onClick = onClick)
            .semantics { contentDescription = label },
        contentAlignment = Alignment.Center,
    ) {
        Icon(icon, null, Modifier.size(picture), tint = if (enabled) tint else tint.copy(alpha = 0.35f))
        if (badge) Box(Modifier.align(Alignment.TopEnd).padding(size * 0.22f).size(7.dp).background(MaterialTheme.colorScheme.primary, CircleShape))
    }
}

/** A pill that is on or off. */
@Composable
fun Pill(text: String, on: Boolean, onClick: () -> Unit, modifier: Modifier = Modifier, color: Color = Ink.paper) {
    val back by animateColorAsState(if (on) color else Ink.raised, label = "pill")
    Box(
        modifier.heightIn(min = 44.dp).clip(RoundedCornerShape(22.dp)).background(back)
            .toggleable(on, role = Role.Checkbox) { onClick() }.padding(horizontal = 16.dp, vertical = 8.dp),
        contentAlignment = Alignment.Center,
    ) {
        Text(text, color = if (on) Ink.night else Ink.paper, style = MaterialTheme.typography.labelLarge, maxLines = 1, overflow = TextOverflow.Ellipsis)
    }
}

@Composable
fun Action(text: String, onClick: () -> Unit, modifier: Modifier = Modifier, icon: ImageVector? = null, strong: Boolean = false, enabled: Boolean = true) {
    Row(
        modifier.heightIn(min = 48.dp).clip(RoundedCornerShape(24.dp))
            .then(if (strong) Modifier.background(Ink.paper) else Modifier.border(BorderStroke(1.dp, Ink.rail), RoundedCornerShape(24.dp)))
            .clickable(enabled = enabled, role = Role.Button, onClick = onClick).padding(horizontal = 18.dp, vertical = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.Center,
    ) {
        val c = (if (strong) Ink.night else Ink.paper).copy(alpha = if (enabled) 1f else 0.4f)
        if (icon != null) {
            Icon(icon, null, Modifier.size(20.dp), tint = c)
            Spacer(Modifier.width(10.dp))
        }
        Text(text, color = c, style = MaterialTheme.typography.labelLarge)
    }
}

/** A line with a glowing handle, the same for the shares and for the time. [onDone] = the finger is up. */
@Composable
fun Track(
    value: Float, name: String, spoken: String, color: Color, onChange: (Float) -> Unit, onDone: () -> Unit,
    modifier: Modifier = Modifier, enabled: Boolean = true,
) {
    val change by rememberUpdatedState(onChange)
    val done by rememberUpdatedState(onDone)
    Canvas(
        modifier.fillMaxWidth().height(44.dp)
            .pointerInput(enabled) {
                if (!enabled) return@pointerInput
                val pad = HANDLE.toPx()
                fun at(x: Float) = ((x - pad) / (size.width - 2 * pad).coerceAtLeast(1f)).coerceIn(0f, 1f)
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
                progressBarRangeInfo = ProgressBarRangeInfo(value, 0f..1f)
                if (enabled) setProgress { v ->
                    change(v.coerceIn(0f, 1f))
                    done()
                    true
                } else disabled()
            },
    ) {
        val r = HANDLE.toPx()
        val h = 6.dp.toPx()
        val y = size.height / 2
        val x = r + (size.width - 2 * r) * value
        drawRoundRect(Ink.rail, Offset(0f, y - h / 2), Size(size.width, h), CornerRadius(h / 2), alpha = if (enabled) 1f else 0.4f)
        if (!enabled) return@Canvas
        drawRoundRect(color, Offset(0f, y - h / 2), Size(x, h), CornerRadius(h / 2))
        val center = Offset(x, y)
        drawCircle(Brush.radialGradient(listOf(color.copy(alpha = 0.5f), Color.Transparent), center, r * 2.6f), r * 2.6f, center)
        drawCircle(color.copy(alpha = 0.45f), r + 3.dp.toPx(), center)
        drawCircle(Color.White, r, center)
    }
}

private val HANDLE = 7.5.dp

@Composable
fun SectionTitle(text: String, modifier: Modifier = Modifier, trailing: @Composable RowScope.() -> Unit = {}) {
    Row(modifier.fillMaxWidth().padding(top = 18.dp, bottom = 8.dp), verticalAlignment = Alignment.CenterVertically) {
        Text(text, Modifier.weight(1f), style = MaterialTheme.typography.titleMedium, color = Ink.paper)
        trailing()
    }
}
