package cz.garon.musicgenerator.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.gestures.awaitHorizontalTouchSlopOrCancellation
import androidx.compose.foundation.gestures.horizontalDrag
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
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.input.pointer.pointerInput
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
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.SongMap
import kotlinx.coroutines.delay
import kotlin.math.roundToInt
import kotlin.math.sqrt

@Composable
internal fun SongMapSheet(
    playback: Playback,
    piece: Piece,
    onClose: () -> Unit,
    onPlay: (Int) -> Unit,
    initialBar: Int? = null,
    fromLibrary: Boolean = false,
) {
    var map by remember(piece) { mutableStateOf<SongMap?>(null) }
    var failed by remember(piece) { mutableStateOf(false) }
    var showChords by rememberSaveable(piece.seed) { mutableStateOf(false) }
    var picked by rememberSaveable(piece.seed, initialBar) { mutableStateOf(initialBar ?: if (fromLibrary) 0 else null) }
    LaunchedEffect(piece) {
        map = playback.map(piece)
        failed = map == null
    }
    SheetFrame(onClose, whole = true) {
        if (showChords) {
            ChordPanel(playback, piece, picked, { showChords = false }, onClose)
            return@SheetFrame
        }
        Row(Modifier.fillMaxWidth().padding(horizontal = 12.dp), verticalAlignment = Alignment.CenterVertically) {
            if (fromLibrary) RoundButton(Icons.Back, stringResource(R.string.map_back), onClose, size = 48.dp)
            Text(stringResource(R.string.map_title), Modifier.weight(1f).padding(start = if (fromLibrary) 0.dp else 8.dp).semantics { heading() }, style = MaterialTheme.typography.titleLarge)
            TextButton({ showChords = true }) {
                Icon(Icons.Piano, null, Modifier.size(21.dp))
                Text(stringResource(R.string.chords), Modifier.padding(start = 6.dp))
            }
            if (!fromLibrary) RoundButton(Icons.Close, stringResource(R.string.map_close), onClose, size = 48.dp)
        }
        val score = map
        if (score == null) {
            Box(Modifier.fillMaxWidth().fillMaxHeight(), contentAlignment = Alignment.Center) {
                if (failed) Hint(stringResource(R.string.map_failed)) else CircularProgressIndicator()
            }
        } else MapPanel(playback, piece, score, initialBar, picked, { picked = it }, onPlay)
    }
}

internal fun sectionColor(section: Char) = when (section) {
    'a' -> Color(0xFF70AEFF)
    'b', 'd' -> Color(0xFFFF5FAF)
    'p', 'u' -> Color(0xFFAE91FF)
    'c', 's' -> Color(0xFFFFBB69)
    'k' -> Color(0xFF82E2BA)
    else -> Color(0xFF92A0BD)
}

@Composable
private fun MapPanel(playback: Playback, piece: Piece, map: SongMap, initial: Int?, picked: Int?, pick: (Int) -> Unit, play: (Int) -> Unit) {
    val res = LocalResources.current
    val current by playback.piece.collectAsStateWithLifecycle()
    val phase by playback.phase.collectAsStateWithLifecycle()
    val number by playback.number.collectAsStateWithLifecycle()
    val same = current?.sameVersion(piece) == true
    var live by remember(piece) {
        val now = Now()
        mutableIntStateOf(if (same && picked == null && playback.now(now)) now.pieceBar else 0)
    }
    var changes by rememberSaveable(piece.seed, initial) { mutableStateOf(initial != null && piece.changes.isNotEmpty()) }
    if (same && picked == null) WhileResumedEffect(piece, phase, number) {
        val now = Now()
        while (true) {
            val heard = playback.now(now)
            if (heard) live = now.pieceBar
            if (phase != Phase.Playing) break
            // Only the bar number moves. A seek or replay restarts this wait via number.
            delay(if (heard) ((1f - now.phase) * now.barSeconds * 1000).toLong().coerceIn(50L, 3000L) else 200L)
        }
    }
    val selected = (picked ?: live).coerceIn(map.bars.indices)
    val bar = map.bars[selected]
    val at = Words.duration(bar.startMs)
    val position = stringResource(R.string.map_bar, selected + 1, map.bars.size)
    val section = stringResource(Words.section(bar.section))
    // Where the genres play together, a change of the shares is only another balance.
    val cues = remember(piece, map) { if (playback.castOf(piece) == null) piece.changes.filter { it.bar in map.bars.indices } else emptyList() }
    val chart: @Composable (Boolean) -> Unit = { showHint ->
        Column {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                Text(Words.title(res, piece), Modifier.weight(1f), style = MaterialTheme.typography.titleMedium, maxLines = 1, overflow = TextOverflow.Ellipsis)
                Text(Words.duration(map.durationMs), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium)
            }
            ScoreChart(map, selected, cues.map { it.bar }, "$position · $section · $at", pick)
            Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                RoundButton(Icons.Minus, stringResource(R.string.map_previous), { pick((selected - 1).coerceAtLeast(0)) }, size = 48.dp, fill = Ink.raised)
                Column(Modifier.weight(1f), horizontalAlignment = Alignment.CenterHorizontally) {
                    Text(section, color = sectionColor(bar.section), style = MaterialTheme.typography.titleMedium)
                    Text("$position · ${bar.bpm.roundToInt()} BPM", color = Ink.quiet, style = MaterialTheme.typography.bodySmall)
                }
                RoundButton(Icons.Plus, stringResource(R.string.map_next), { pick((selected + 1).coerceAtMost(map.bars.lastIndex)) }, size = 48.dp, fill = Ink.raised)
            }
            Action(stringResource(R.string.map_play, at), { play(selected) }, Modifier.fillMaxWidth().padding(top = 14.dp), Icons.Play, strong = true)
            if (showHint) Text(stringResource(R.string.map_hint), Modifier.padding(vertical = 10.dp), style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
        }
    }
    val listState = rememberLazyListState()
    // Reveal the selected row on opening and after a deliberate jump on the
    // graph. Never chase the playhead while the listener is browsing the list.
    val index = if (changes) cues.indexOfLast { it.bar <= selected } else map.sections.indexOfLast { it <= selected }
    LaunchedEffect(changes, picked?.let { index }) {
        listState.scrollToItem((index - 1).coerceAtLeast(0))
    }
    val list: @Composable (Modifier) -> Unit = { modifier ->
        Column(modifier) {
            if (cues.isNotEmpty()) {
                Row(Modifier.padding(vertical = 6.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Pill(stringResource(R.string.map_parts), !changes, { changes = false })
                    Pill(stringResource(R.string.map_changes, cues.size), changes, { changes = true })
                }
            } else SectionTitle(stringResource(R.string.map_parts))
            LazyColumn(state = listState) {
                if (changes && cues.isNotEmpty()) {
                    itemsIndexed(cues) { _, cue ->
                        MapRow(map, cue.bar, selected == cue.bar, stringResource(R.string.map_change, cue.bar + 1),
                            Words.tiedMix(res, playback.catalog, cue.tuning), stringResource(R.string.map_play_change), play)
                    }
                } else {
                    itemsIndexed(map.sections) { i, start ->
                        val end = map.sections.getOrNull(i + 1) ?: map.bars.size
                        MapRow(map, start, selected in start until end, stringResource(Words.section(map.bars[start].section)),
                            stringResource(R.string.map_range, start + 1, end), stringResource(R.string.map_play_section), play)
                    }
                }
                item { Spacer(Modifier.height(20.dp)) }
            }
        }
    }
    BoxWithConstraints(Modifier.fillMaxWidth().fillMaxHeight().padding(horizontal = 20.dp).navigationBarsPadding().padding(top = 8.dp)) {
        if (maxWidth > 560.dp && maxHeight < 520.dp) {
            val showHint = maxHeight >= 300.dp
            Row(horizontalArrangement = Arrangement.spacedBy(24.dp)) {
                Column(Modifier.weight(1f).verticalScroll(rememberScrollState())) { chart(showHint) }
                list(Modifier.weight(1f))
            }
        } else {
            val chartHeight = maxHeight * 0.62f
            Column {
                Column(Modifier.heightIn(max = chartHeight).verticalScroll(rememberScrollState())) { chart(true) }
                list(Modifier.weight(1f))
            }
        }
    }
}

@Composable
private fun MapRow(map: SongMap, bar: Int, selected: Boolean, title: String, subtitle: String, label: String, play: (Int) -> Unit) {
    val color = sectionColor(map.bars[bar].section)
    Row(
        Modifier.fillMaxWidth().clip(RoundedCornerShape(14.dp)).background(if (selected) Ink.raised else Color.Transparent)
            .clickable(role = Role.Button, onClickLabel = label) { play(bar) }.heightIn(min = 60.dp).padding(horizontal = 12.dp, vertical = 7.dp),
        horizontalArrangement = Arrangement.spacedBy(12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(Modifier.size(10.dp).background(color, CircleShape))
        Column(Modifier.weight(1f)) {
            Text(title, style = MaterialTheme.typography.titleSmall, color = if (selected) color else Ink.paper)
            Text(subtitle, style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
        }
        Text(Words.duration(map.time(bar)), style = MaterialTheme.typography.labelLarge)
        Icon(Icons.Play, null, Modifier.size(18.dp), tint = if (selected) color else Ink.quiet)
    }
}

/** One mark per bar. Width follows elapsed time, height follows intensity and note attacks. */
@Composable
private fun ScoreChart(map: SongMap, selected: Int, changes: List<Int>, description: String, onPick: (Int) -> Unit) {
    val label = stringResource(R.string.map_seek)
    val choose by rememberUpdatedState(onPick)
    val highest = remember(map) { map.bars.maxOf { it.activity }.coerceAtLeast(0.01f) }
    Canvas(
        Modifier.fillMaxWidth().height(100.dp)
            .pointerInput(map) {
                val pad = 5.dp.toPx()
                fun point(x: Float) {
                    val fraction = ((x - pad) / (size.width - 2 * pad)).coerceIn(0f, 1f)
                    choose(map.barAt((fraction * map.durationMs).toLong()))
                }
                awaitEachGesture {
                    val down = awaitFirstDown(requireUnconsumed = false)
                    val slop = awaitHorizontalTouchSlopOrCancellation(down.id) { change, _ -> change.consume() }
                    if (slop == null) {
                        val up = currentEvent.changes.firstOrNull { it.id == down.id }
                        if (up != null && !up.pressed && !up.isConsumed &&
                            (up.position - down.position).getDistance() < viewConfiguration.touchSlop) point(up.position.x)
                    } else {
                        point(slop.position.x)
                        horizontalDrag(slop.id) { point(it.position.x); it.consume() }
                    }
                }
            }.semantics {
                contentDescription = label
                stateDescription = description
                progressBarRangeInfo = ProgressBarRangeInfo((selected + 1).toFloat(), 1f..map.bars.size.toFloat(), (map.bars.size - 2).coerceAtLeast(0))
                setProgress { value -> choose((value.roundToInt() - 1).coerceIn(map.bars.indices)); true }
            },
    ) {
        val pad = 5.dp.toPx()
        val mid = size.height / 2
        fun x(i: Int) = pad + (size.width - 2 * pad) * map.time(i) / map.durationMs
        map.bars.forEachIndexed { i, b ->
            val start = x(i)
            val end = x(i + 1)
            val amplitude = 0.1f + 0.4f * b.energy + 0.5f * sqrt(b.activity / highest)
            val half = (mid - 14.dp.toPx()) * amplitude
            val color = sectionColor(b.section).copy(alpha = if (i < selected) 0.45f else 1f)
            val center = (start + end) / 2
            drawLine(color, Offset(center, mid - half), Offset(center, mid + half), ((end - start) * 0.68f).coerceAtLeast(1f), StrokeCap.Round)
        }
        for (i in changes) drawCircle(Ink.paper, 2.5.dp.toPx(), Offset(x(i), size.height - 7.dp.toPx()))
        val cursor = x(selected)
        drawLine(Ink.paper, Offset(cursor, pad * 2), Offset(cursor, size.height - pad * 2), 2.dp.toPx(), StrokeCap.Round)
        drawCircle(Ink.paper, 4.dp.toPx(), Offset(cursor, pad * 2))
    }
}
