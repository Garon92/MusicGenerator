package cz.garon.musicgenerator.ui

import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateDpAsState
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.snap
import androidx.compose.animation.core.tween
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
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.draw.dropShadow
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.CompositingStrategy
import androidx.compose.ui.graphics.PathEffect
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.graphics.shadow.Shadow
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.ProgressBarRangeInfo
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.progressBarRangeInfo
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.setProgress
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.text.TextLayoutResult
import androidx.compose.ui.text.TextMeasurer
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.rememberTextMeasurer
import androidx.compose.ui.text.style.LineBreak
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.Tuning
import kotlin.math.abs
import kotlin.math.roundToInt

// The mix as one neon tube, the same as on the web (docs/player/tube.js).

private val NARROW = 42.dp
private val GRIP = 10.dp
private val SLOT = 40.dp

@Composable
internal fun MixHeading(empty: Boolean, onKeep: (() -> Unit)?, onClear: () -> Unit) {
    Row(Modifier.fillMaxWidth().heightIn(min = 44.dp), verticalAlignment = Alignment.CenterVertically) {
        Text(stringResource(R.string.mix_title), Modifier.weight(1f).semantics { heading() }, style = MaterialTheme.typography.titleLarge, maxLines = 1)
        @Composable
        fun action(text: String, onClick: () -> Unit) = Box(
            Modifier.heightIn(min = 44.dp).clip(RoundedCornerShape(22.dp)).clickable(role = Role.Button, onClick = onClick).padding(horizontal = 12.dp),
            contentAlignment = Alignment.Center,
        ) { Text(text, color = Ink.quiet, style = MaterialTheme.typography.labelLarge) }
        if (onKeep != null) action(stringResource(R.string.preset_save), onKeep)
        if (!empty) action(stringResource(R.string.clear), onClear)
    }
}

/**
 * How much smaller letters [text] needs to fit on one line of [width] pixels. Less than [least] means that it does not fit.
 * Letters stand on whole pixels, so the width does not follow their size exactly and every size has to be measured.
 */
internal fun TextMeasurer.fit(text: String, style: TextStyle, width: Int, least: Float): Float {
    fun wide(size: Float) = measure(text, style.copy(fontSize = style.fontSize * size), softWrap = false, maxLines = 1).size.width
    var size = (width.toFloat() / wide(1f)).coerceAtMost(1f)
    while (size >= least && wide(size) > width) size -= 0.01f
    return size
}

/** Always says what the next step can be. Whoever has moved a share reads the shares. */
@Composable
internal fun Coach(catalog: Catalog, tuning: Tuning, skilled: Boolean) {
    val res = LocalResources.current
    val style = MaterialTheme.typography.bodyMedium.copy(color = Ink.quiet)
    val text = when {
        tuning.empty -> stringResource(R.string.coach_none)
        tuning.mix.size == 1 -> stringResource(R.string.coach_one)
        !skilled -> stringResource(R.string.coach_drag)
        else -> stringResource(R.string.coach_shares, Words.shares(res, catalog, tuning))
    }
    // One line if it can be read, with smaller letters for several shares. Only long names get a second line.
    BoxWithConstraints(Modifier.fillMaxWidth().heightIn(min = with(LocalDensity.current) { style.lineHeight.toDp() }), contentAlignment = Alignment.CenterStart) {
        val letters = rememberTextMeasurer()
        val size = remember(text, style, constraints.maxWidth) { letters.fit(text, style, constraints.maxWidth, 0.8f) }
        if (size >= 0.8f) BasicText(text, style = style.copy(fontSize = style.fontSize * size), softWrap = false, maxLines = 1)
        else BasicText(text, style = style.copy(fontSize = 12.sp, lineHeight = 16.sp, lineBreak = LineBreak.Heading))
    }
}

/**
 * Every genre lights a piece as long as its share. A finger moves the nearest divide, wherever it lands.
 * [onShift] gets the shares under the finger, [onDone] comes when it leaves.
 */
@Composable
internal fun Tube(
    catalog: Catalog, tuning: Tuning, turning: Boolean, onShift: (Tuning) -> Unit, onDone: () -> Unit, onRemove: (Style) -> Unit, onAdd: () -> Unit,
    modifier: Modifier = Modifier,
) = BoxWithConstraints(modifier.fillMaxWidth().height(48.dp)) {
    val styles = tuning.mix.mapNotNull { catalog.style(it.style) }
    val count = tuning.mix.size
    if (styles.size < count) return@BoxWithConstraints
    val full = count == Tuning.MAX_STYLES
    var held by remember { mutableStateOf<Int?>(null) }
    val percents = tuning.percents()
    val now by rememberUpdatedState(tuning)
    val shift by rememberUpdatedState(onShift)
    val done by rememberUpdatedState(onDone)

    // The narrowest piece belongs to the smallest share, the rest of the room is divided evenly by the percent.
    val room = maxWidth - NARROW * count - GRIP * (count - 1) - if (full) 0.dp else SLOT + GRIP
    val percent = room.coerceAtLeast(0.dp) / (100 - 100 * Tuning.MIN_SHARE * count)
    fun width(weight: Float): Dp = NARROW + percent * (100 * (weight - Tuning.MIN_SHARE))
    val widths = tuning.mix.map { width(it.weight) }
    val places by rememberUpdatedState(widths.runningReduce { sum, w -> sum + GRIP + w }.map { it + GRIP / 2 })
    val pulse = if (!turning) null else rememberInfiniteTransition(label = "turning")
        .animateFloat(1f, 0.55f, infiniteRepeatable(tween(600), RepeatMode.Reverse), label = "turning")

    Row(
        Modifier.fillMaxWidth().pointerInput(count, percent) {
            if (count < 2) return@pointerInput
            // Five genres on a small phone leave little room. Do not let one point jump over several percent.
            val unit = maxOf(percent.toPx(), 1.2.dp.toPx())
            awaitEachGesture {
                val down = awaitFirstDown(requireUnconsumed = false)
                val slop = awaitHorizontalTouchSlopOrCancellation(down.id) { change, _ -> change.consume() } ?: return@awaitEachGesture
                val from = now
                val divide = (0 until count - 1).minBy { abs(places[it].toPx() - down.position.x) }
                fun move(x: Float) {
                    val moved = from.mix[divide].weight * 100 + (x - slop.position.x) / unit
                    shift(from.divided(divide, moved.roundToInt() / 100f))
                }
                held = divide
                move(slop.position.x)
                horizontalDrag(slop.id) {
                    move(it.position.x)
                    it.consume()
                }
                held = null
                done()
            }
        },
        verticalAlignment = Alignment.CenterVertically,
    ) {
        styles.forEachIndexed { i, style ->
            key(style.id) {
                if (i > 0) Grip(styles[i - 1], style, percents[i - 1], percents[i], held == i - 1) {
                    onShift(tuning.divided(i - 1, it / 100f))
                    onDone()
                }
                val size by animateDpAsState(widths[i], if (held != null) snap() else tween(200), label = "share")
                Capsule(
                    style, percents[i], if (count == 1) Dp.Unspecified else size, held != null, { onRemove(style) },
                    Modifier.graphicsLayer {
                        alpha = pulse?.value ?: 1f
                        compositingStrategy = CompositingStrategy.ModulateAlpha     // the glow reaches out of the bounds
                    }.then(if (count == 1) Modifier.weight(1f) else Modifier.width(size)),
                )
            }
        }
        if (!full) Slot(stringResource(R.string.slot), if (count == 0) stringResource(R.string.slot_none) else if (count == 1) stringResource(R.string.slot_one) else "", onAdd,
            if (count == 0) Modifier.fillMaxWidth() else Modifier.padding(start = GRIP).then(if (count > 1) Modifier.width(SLOT) else Modifier))
    }
}

@Composable
private fun Capsule(style: Style, percent: Int, width: Dp, dragging: Boolean, onRemove: () -> Unit, modifier: Modifier) {
    val name = stringResource(style.title)
    val remove = stringResource(R.string.remove_style, name)
    val shape = RoundedCornerShape(16.dp)
    val light = lerp(style.color, Color.White, 0.45f)
    val alone = width == Dp.Unspecified
    val short = !alone && width < 68.dp
    val wide = alone || width > 190.dp
    Box(
        modifier.fillMaxHeight().dropShadow(shape, Shadow(14.dp, style.color, alpha = 0.3f)).clip(shape).background(Ink.night)
            .background(style.color.copy(alpha = 0.2f)).border(1.5.dp, style.color, shape)
            // A short piece has no room for a separate cross, so all of it puts the genre out.
            .then(if (short) Modifier.clickable(role = Role.Button, onClickLabel = remove, onClick = onRemove).semantics { contentDescription = remove } else Modifier),
    ) {
        if (short || dragging && !wide && width < 104.dp) {
            Sign(style.id, style.color, Modifier.align(Alignment.Center).padding(bottom = if (dragging) 14.dp else 0.dp).size(if (dragging) 20.dp else 22.dp), lit = true)
            if (!dragging) Icon(Icons.Close, null, Modifier.align(Alignment.TopEnd).padding(5.dp).size(11.dp), tint = light)
            else Text("$percent %", Modifier.align(Alignment.BottomCenter).padding(bottom = 3.dp), color = light, fontSize = 11.sp, lineHeight = 14.sp, fontWeight = FontWeight.Bold, maxLines = 1, softWrap = false)
        } else Row(Modifier.fillMaxHeight(), verticalAlignment = Alignment.CenterVertically) {
            Sign(style.id, style.color, Modifier.padding(start = if (wide) 10.dp else 8.dp).size(26.dp), lit = true)
            Name(name, if (wide) 13.5f else 12.5f, Modifier.weight(1f).padding(start = if (wide) 8.dp else 6.dp))
            if (dragging || wide && !alone) Text("$percent %", Modifier.padding(start = 4.dp, end = if (dragging) 11.dp else 0.dp), color = light, style = MaterialTheme.typography.labelMedium, maxLines = 1, softWrap = false)
            if (!dragging) Box(
                Modifier.width(if (wide) 36.dp else 28.dp).fillMaxHeight().clickable(role = Role.Button, onClickLabel = remove, onClick = onRemove).semantics { contentDescription = remove },
                contentAlignment = Alignment.Center,
            ) { Icon(Icons.Close, null, Modifier.size(15.dp), tint = light) }
        }
    }
}

/** A name cut in half helps nobody, the sign beside it does. */
@Composable
private fun Name(text: String, size: Float, modifier: Modifier) {
    // Android does not break a line after a hyphen by itself.
    val shown = remember(text) { text.replace("-", "-\u200B") }
    var layout by remember(shown, size) { mutableStateOf<TextLayoutResult?>(null) }
    BasicText(
        shown,
        modifier.drawWithContent {
            val lines = layout ?: return@drawWithContent
            val whole = !lines.hasVisualOverflow && (0 until lines.lineCount - 1).all { shown[lines.getLineEnd(it) - 1] in " -/\u200B" }
            if (whole) drawContent()
        },
        style = TextStyle(color = Ink.paper, fontFamily = Plain, fontWeight = FontWeight.Bold, fontSize = size.sp, lineHeight = (size * 1.15f).sp, lineBreak = LineBreak.Heading),
        maxLines = 2, overflow = TextOverflow.Clip, onTextLayout = { layout = it },
    )
}

@Composable
private fun Grip(left: Style, right: Style, share: Int, rest: Int, held: Boolean, onShare: (Int) -> Unit) {
    val names = listOf(stringResource(left.title), stringResource(right.title))
    val label = stringResource(R.string.divide, names[0], names[1])
    val least = 100 * Tuning.MIN_SHARE
    val most = share + rest - least
    Canvas(
        Modifier.width(GRIP).fillMaxHeight().semantics {
            contentDescription = label
            stateDescription = "${names[0]} $share %, ${names[1]} $rest %"
            progressBarRangeInfo = ProgressBarRangeInfo(share.toFloat(), least..most.coerceAtLeast(least), 0)
            setProgress { onShare(it.roundToInt()); true }
        },
    ) {
        val grow = if (held) 1.3f else 1f
        val bar = Size(4.dp.toPx() * grow, 22.dp.toPx() * grow)
        drawRoundRect(Ink.paper, Offset((size.width - bar.width) / 2, (size.height - bar.height) / 2), bar, CornerRadius(bar.width / 2))
    }
}

/** The empty place says that more genres can come. */
@Composable
private fun Slot(label: String, text: String, onAdd: () -> Unit, modifier: Modifier) = Row(
    modifier.fillMaxHeight().clip(RoundedCornerShape(16.dp)).drawBehind {
        val line = 1.5.dp.toPx()
        drawRoundRect(
            Color(0xFF6D6F88), Offset(line / 2, line / 2), Size(size.width - line, size.height - line), CornerRadius(15.dp.toPx()),
            Stroke(line, pathEffect = PathEffect.dashPathEffect(floatArrayOf(4.dp.toPx(), 4.dp.toPx()))),
        )
    }.clickable(role = Role.Button, onClickLabel = label, onClick = onAdd).semantics { contentDescription = label }.padding(horizontal = if (text.isEmpty()) 0.dp else 13.dp),
    verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.Center,
) {
    Icon(Icons.Plus, null, Modifier.size(18.dp), tint = Ink.quiet)
    if (text.isNotEmpty()) {
        Spacer(Modifier.width(8.dp))
        Text(text, color = Ink.quiet, style = MaterialTheme.typography.labelLarge, maxLines = 1, overflow = TextOverflow.Ellipsis)
    }
}
