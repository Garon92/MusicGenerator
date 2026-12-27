package cz.garon.musicgenerator.ui

import androidx.activity.compose.BackHandler
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.collectIsDraggedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.navigationBarsPadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.TextAutoSize
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.platform.LocalView
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.ChordChart
import cz.garon.musicgenerator.model.ChordCue
import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.MixPart
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.SongMap
import kotlinx.coroutines.delay
import kotlin.math.roundToInt

/** A chart follows the audible song until the listener picks a chord to study. */
@Composable
internal fun ChordPanel(playback: Playback, piece: Piece, initial: Int?, back: () -> Unit, close: () -> Unit) {
    val current by playback.piece.collectAsState()
    val number by playback.number.collectAsState()
    val state by playback.phase.collectAsState()
    var picked by rememberSaveable { mutableStateOf(initial) }
    var offset by rememberSaveable { mutableFloatStateOf(0f) }
    var pinned by remember { mutableStateOf(piece) }
    var waitingFor by rememberSaveable { mutableStateOf<Int?>(null) }
    val live = picked == null
    val target = if (live) current ?: piece else pinned
    val loading = waitingFor != null
    val playing = state.wanted
    BackHandler(onBack = back)
    val view = LocalView.current
    DisposableEffect(view, playing) {
        val old = view.keepScreenOn
        if (playing) view.keepScreenOn = true
        onDispose { view.keepScreenOn = old }
    }
    LaunchedEffect(number, waitingFor) {
        val start = waitingFor ?: return@LaunchedEffect
        if (number != start) {
            picked = null
            waitingFor = null
        }
    }

    Row(Modifier.fillMaxWidth().padding(horizontal = 12.dp), verticalAlignment = Alignment.CenterVertically) {
        RoundButton(Icons.Back, stringResource(R.string.chords_back), back, size = 48.dp)
        Text(stringResource(R.string.chords), Modifier.weight(1f).semantics { heading() }, style = MaterialTheme.typography.titleLarge)
        if (current != null) {
            RoundButton(if (playing) Icons.Pause else Icons.Play, stringResource(if (playing) R.string.pause else R.string.play),
                { waitingFor = null; playback.toggle() }, size = 48.dp, tint = Ink.night, fill = Ink.paper)
        }
        RoundButton(Icons.Close, stringResource(R.string.map_close), close, size = 48.dp)
    }

    var data by remember(target) { mutableStateOf<Pair<ChordChart, SongMap>?>(null) }
    var failed by remember(target) { mutableStateOf(false) }
    LaunchedEffect(target) {
        val chart = playback.chords(target)
        val map = playback.map(target)
        if (chart != null && map != null && chart.bars.size == map.bars.size) data = chart to map
        else failed = true
    }
    val loaded = data
    if (loaded == null) {
        Box(Modifier.fillMaxWidth().fillMaxHeight(), contentAlignment = Alignment.Center) {
            if (failed) Hint(stringResource(R.string.chords_unavailable)) else CircularProgressIndicator()
        }
        return
    }

    val (chart, map) = loaded
    var bar by remember(target) { mutableIntStateOf(0) }
    val phase = remember(target) { mutableFloatStateOf(0f) }
    var cue by remember(target) { mutableStateOf(chart.at(0, 0f)) }
    LaunchedEffect(target, live, state) {
        val now = Now()
        while (live) {
            if (playback.now(now) && now.pieceBar in chart.bars.indices) {
                bar = now.pieceBar
                phase.floatValue = now.phase
                cue = chart.at(bar, now.phase)
            }
            delay(if (state == Phase.Playing) 32 else 160)
        }
    }
    val shown = if (live) cue else chart.at(picked ?: 0, offset)
    val english = LocalResources.current.getBoolean(R.bool.english_titles)
    var browsing by rememberSaveable { mutableStateOf(false) }
    val focus: @Composable (Modifier, Boolean) -> Unit = { modifier, narrow ->
        Column(modifier.verticalScroll(rememberScrollState())) {
            val res = LocalResources.current
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(Words.title(res, target), Modifier.weight(1f), style = MaterialTheme.typography.titleMedium, maxLines = 1, overflow = TextOverflow.Ellipsis)
                MuteMelody(playback)
            }
            if (!narrow) ChordCard(map, chart, shown, live, english) { if (live) phase.floatValue else shown.phase }
            if (!live || browsing) {
                Row(Modifier.fillMaxWidth().padding(top = 8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                    if (!live) {
                        if (loading) Text(stringResource(R.string.chords_wait), Modifier.weight(1f), color = Ink.quiet)
                        else Action(stringResource(R.string.chords_jump, shown.bar + 1), {
                            waitingFor = number
                            browsing = false
                            playback.replay(target, shown.bar)
                        }, Modifier.weight(1f), strong = true)
                    }
                    if (current != null && !loading) TextButton({
                        picked = null
                        browsing = false
                    }, Modifier.then(if (live) Modifier.fillMaxWidth() else Modifier)) { Text(stringResource(R.string.chords_follow)) }
                }
            }
            if (narrow) {
                Spacer(Modifier.height(6.dp))
                ChordCard(map, chart, shown, live, english) { if (live) phase.floatValue else shown.phase }
            }
        }
    }
    val grid: @Composable (Modifier) -> Unit = { modifier ->
        ChordGrid(chart, map, shown, english, !browsing, { browsing = true }, modifier) {
            if (!loading) {
                pinned = target
                picked = it.bar
                offset = it.phase
            }
        }
    }
    BoxWithConstraints(Modifier.fillMaxWidth().fillMaxHeight().navigationBarsPadding().padding(horizontal = 20.dp, vertical = 6.dp)) {
        if (maxWidth > 560.dp && maxHeight < 540.dp) {
            Row(horizontalArrangement = Arrangement.spacedBy(18.dp)) {
                focus(Modifier.weight(1f), true)
                grid(Modifier.weight(1f))
            }
        } else {
            val room = maxOf(maxHeight * 0.66f, maxHeight - 106.dp)
            Column {
                focus(Modifier.heightIn(max = room), room < 364.dp)
                grid(Modifier.fillMaxWidth().weight(1f))
            }
        }
    }
}

@Composable
private fun MuteMelody(playback: Playback) {
    val mix by playback.mix.collectAsState()
    val lead = MixPart.Lead
    val solo = mix.solo
    val label = when {
        mix.silent -> R.string.chords_unmute
        mix.solo != null -> R.string.chords_unsolo
        mix.effective(lead) == 0 -> R.string.chords_restore
        else -> R.string.chords_mute
    }
    TextButton({
        playback.setMix(when {
            mix.silent -> ListeningMix()
            solo != null -> mix.toggleSolo(solo)
            else -> mix.toggleMute(lead)
        })
    }) {
        Icon(if (mix.effective(lead) == 0) Icons.Mute else Icons.Sound, null, Modifier.size(19.dp))
        Spacer(Modifier.width(6.dp))
        Text(stringResource(label))
    }
}

@Composable
private fun ChordCard(map: SongMap, chart: ChordChart, cue: ChordCue, live: Boolean, english: Boolean, phase: () -> Float) {
    val bar = map.bars[cue.bar]
    val color = sectionColor(bar.section)
    val next = remember(chart, cue) { chart.next(cue) }
    val meter = if (cue.metre >= 6) "${cue.metre}/8" else "${cue.metre}/4"
    val line = stringResource(R.string.chords_time, stringResource(Words.section(bar.section)), meter, bar.bpm.roundToInt())
    Column(Modifier.fillMaxWidth().clip(RoundedCornerShape(22.dp)).background(Ink.raised).padding(horizontal = 16.dp, vertical = 14.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text(line, Modifier.weight(1f), style = MaterialTheme.typography.labelLarge, color = color)
            Text(stringResource(R.string.map_bar, cue.bar + 1, map.bars.size), style = MaterialTheme.typography.labelMedium, color = Ink.quiet)
        }
        Canvas(Modifier.padding(vertical = 10.dp).fillMaxWidth().height(5.dp)) {
            val step = (size.width + 4.dp.toPx()) / cue.metre
            val progress = phase() * cue.metre
            repeat(cue.metre) { i ->
                val origin = Offset(i * step, 0f)
                val cell = Size(step - 4.dp.toPx(), size.height)
                val radius = CornerRadius(size.height / 2)
                drawRoundRect(Ink.line, origin, cell, radius)
                val part = (progress - i).coerceIn(0f, 1f)
                if (part > 0) drawRoundRect(color, origin, Size(cell.width * part, cell.height), radius)
            }
        }
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            Column(Modifier.weight(1.3f)) {
                Text(stringResource(if (live) R.string.chords_live else R.string.chords_preview), color = Ink.quiet, style = MaterialTheme.typography.labelMedium)
                Symbol(cue.label(english), Ink.paper, 36)
            }
            if (next != null) Column(Modifier.weight(1f)) {
                Text(stringResource(R.string.chords_next) + " · " + stringResource(R.string.map_change, next.bar + 1), color = Ink.quiet, style = MaterialTheme.typography.labelMedium)
                Symbol(next.label(english), color, 24)
            }
        }
        val notes = remember(cue, english) { cue.tones(english).joinToString("  ·  ") }
        Keyboard(cue, color)
        Text(notes, Modifier.align(Alignment.CenterHorizontally), color = Ink.paper, style = MaterialTheme.typography.labelLarge)
    }
}

@Composable
private fun Symbol(label: String, color: Color, max: Int, modifier: Modifier = Modifier) {
    BasicText(
        label, modifier, style = TextStyle(fontFamily = Loud, fontWeight = FontWeight.Medium, color = color),
        maxLines = 1, softWrap = false, autoSize = TextAutoSize.StepBased(minFontSize = 10.sp, maxFontSize = max.sp, stepSize = 0.5.sp),
    )
}

/** One octave, C through B. The larger dot marks the root, even for an inversion. */
@Composable
private fun Keyboard(chord: ChordCue, color: Color) {
    Canvas(Modifier.fillMaxWidth().padding(vertical = 10.dp).height(78.dp)) {
        val gap = 2.dp.toPx()
        val stride = (size.width + gap) / 7f
        val radius = CornerRadius(4.dp.toPx())
        fun key(pc: Int, center: Float, width: Float, height: Float, black: Boolean) {
            val x = center * stride - gap / 2
            val corner = Offset(x - width / 2, 0f)
            val active = chord.mask and (1 shl pc) != 0
            val normal = if (black) Ink.night else Ink.paper
            if (black) drawRoundRect(Ink.raised, corner - Offset(gap, 0f), Size(width + 2 * gap, height + gap), radius)
            drawRoundRect(if (active) color else normal, corner, Size(width, height), radius)
            if (active) drawCircle(Ink.night, (if (pc == chord.root) 5 else 3).dp.toPx(), Offset(x, height - 11.dp.toPx()))
        }
        val white = intArrayOf(0, 2, 4, 5, 7, 9, 11)
        white.forEachIndexed { index, pc -> key(pc, index + 0.5f, stride - gap, size.height, false) }
        white.forEachIndexed { index, pc ->
            if (pc != 4 && pc != 11) key(pc + 1, index + 1f, stride * 0.6f, size.height * 0.61f, true)
        }
    }
}

/** One column per bar. Split bars offer each chord individually. */
@Composable
private fun ChordGrid(
    chart: ChordChart, map: SongMap, shown: ChordCue, english: Boolean,
    follow: Boolean, browse: () -> Unit, modifier: Modifier, pick: (ChordCue) -> Unit,
) {
    BoxWithConstraints(modifier.padding(top = 8.dp)) {
        val columns = when {
            maxWidth < 260.dp -> 2
            maxWidth < 340.dp -> 3
            else -> 4
        }
        val rows = remember(chart, columns) {
            map.sections.flatMapIndexed { i, first ->
                val end = map.sections.getOrNull(i + 1) ?: chart.bars.size
                (first until end).chunked(columns)
            }
        }
        val state = rememberLazyListState()
        val dragged by state.interactionSource.collectIsDraggedAsState()
        LaunchedEffect(dragged) { if (dragged) browse() }
        val row = rows.indexOfFirst { shown.bar in it }.coerceAtLeast(0)
        LaunchedEffect(rows, row, follow) {
            if (follow) state.scrollToItem(if (maxHeight > 254.dp) (row - 1).coerceAtLeast(0) else row)
        }
        LazyColumn(state = state, verticalArrangement = Arrangement.spacedBy(7.dp)) {
            itemsIndexed(rows) { _, indices ->
                val first = map.bars[indices.first()]
                val tint = sectionColor(first.section)
                Column {
                    if (first.inSection == 0) {
                        Row(Modifier.fillMaxWidth().padding(vertical = 5.dp), horizontalArrangement = Arrangement.SpaceBetween) {
                            Text(stringResource(Words.section(first.section)), style = MaterialTheme.typography.labelLarge, color = tint)
                            Text(Words.duration(first.startMs), style = MaterialTheme.typography.labelMedium, color = Ink.quiet)
                        }
                    }
                    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        for (n in indices) {
                            Column(Modifier.weight(1f).clip(RoundedCornerShape(13.dp)).background(Ink.raised)) {
                                for (chord in chart.bars[n]) {
                                    val active = chord == shown
                                    val label = chord.label(english)
                                    val hint = stringResource(R.string.chords_pick, label, n + 1)
                                    Column(
                                        Modifier.fillMaxWidth().background(if (active) tint else Color.Transparent)
                                            .clickable(role = Role.Button, onClickLabel = hint) { pick(chord) }
                                            .heightIn(min = 52.dp).padding(horizontal = 8.dp, vertical = 5.dp),
                                        verticalArrangement = Arrangement.Center,
                                    ) {
                                        Text((n + 1).toString(), color = if (active) Ink.night else Ink.quiet, style = MaterialTheme.typography.labelSmall)
                                        Symbol(label, if (active) Ink.night else Ink.paper, 16, Modifier.fillMaxWidth())
                                    }
                                }
                            }
                        }
                        repeat(columns - indices.size) { Spacer(Modifier.weight(1f)) }
                    }
                }
            }
            item { Hint(stringResource(R.string.chords_hint)) }
        }
    }
}
