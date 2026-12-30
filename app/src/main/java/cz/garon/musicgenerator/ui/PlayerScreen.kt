package cz.garon.musicgenerator.ui

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.animateColorAsState
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.animateScrollBy
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.WindowInsetsSides
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.imePadding
import androidx.compose.foundation.layout.isImeVisible
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.only
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.requiredSize
import androidx.compose.foundation.layout.safeDrawing
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyGridPrefetchStrategy
import androidx.compose.foundation.lazy.grid.LazyGridScope
import androidx.compose.foundation.lazy.grid.LazyGridState
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.rememberLazyGridState
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.TextAutoSize
import androidx.compose.foundation.text.input.TextFieldState
import androidx.compose.foundation.text.input.rememberTextFieldState
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.SnackbarData
import androidx.compose.material3.SnackbarDuration
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.SnackbarResult
import androidx.compose.material3.Text
import androidx.compose.material3.ripple
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.SideEffect
import androidx.compose.runtime.Stable
import androidx.compose.runtime.derivedStateOf
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.runtime.snapshotFlow
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.drawIntoCanvas
import androidx.compose.ui.graphics.drawscope.withTransform
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.layout.layout
import androidx.compose.ui.platform.LocalAccessibilityManager
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.LiveRegionMode
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.liveRegion
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.LineBreak
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.em
import androidx.compose.ui.unit.max
import androidx.compose.ui.unit.min
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Cast
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.ChordCue
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Preset
import cz.garon.musicgenerator.model.READY_MADE
import cz.garon.musicgenerator.model.SongMap
import cz.garon.musicgenerator.model.Tuning
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.drop
import kotlinx.coroutines.launch
import kotlinx.coroutines.withTimeoutOrNull

private enum class Sheet { Library, Timer, About, Map, Name }

/** One page: the ribbon with the chosen genres, the piece, the mix and everything there is to choose from. The buttons stay at hand. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
fun PlayerScreen(playback: Playback, still: Boolean) {
    val catalog = playback.catalog
    val library = playback.library
    val tuning by library.tuning.collectAsStateWithLifecycle()
    val presets by library.presets.collectAsStateWithLifecycle()
    val skilled by library.skilled.collectAsStateWithLifecycle()
    val phase by playback.phase.collectAsStateWithLifecycle()
    val piece by playback.piece.collectAsStateWithLifecycle()
    val cast by playback.cast.collectAsStateWithLifecycle()
    // The time line and the tube go through the genres in the same order.
    val colors = remember(tuning) { tuning.mix.map { catalog.color(it.style) to it.weight } }
    val lead by animateColorAsState(cast?.leader?.color ?: colors.maxByOrNull { it.second }?.first ?: Ink.unlit, label = "lead")
    var sheet by rememberSaveable { mutableStateOf<Sheet?>(null) }
    var open by rememberSaveable { mutableIntStateOf(0) }
    val query = rememberTextFieldState()
    val field = remember { MutableInteractionSource() }
    // A keyboard over a sheet belongs to the sheet. The page below it stays where it is.
    val typing = field.collectIsFocusedAsState().value && WindowInsets.isImeVisible
    val pulse = rememberPulse(playback, phase == Phase.Playing || phase == Phase.Loading, still, covered = sheet != null)
    val place = rememberPlace(playback, piece, pulse)
    val notes = rememberNotes()
    val die = remember { Die() }
    val scope = rememberCoroutineScope()
    val res = LocalResources.current

    val ready = remember(res) { READY_MADE.map { Mood(res.getString(it.title), it.tuning) } }
    val own = remember(presets) { presets.map { Mood(it.name, it.tuning, it) } }
    fun known(t: Tuning) = own.any { it.tuning == t } || ready.any { it.tuning == t }
    val shelves = remember(catalog) { shelves(catalog) }
    val wanted = query.text.toString()
    val offer = remember(shelves, open, own, ready, wanted) { Offer(catalog, shelves, open, own, ready, wanted) { res.getString(it) } }

    // The keyboard would cover what has just been chosen.
    val focus = LocalFocusManager.current

    /** Lights a genre or puts it out. Every change can be taken back or turned into the genre alone. */
    fun toggle(style: Style) {
        focus.clearFocus()
        val before = library.tuning.value
        val back = playback.returning()
        val name = res.getString(style.title)
        val alone = { playback.selectGenres(Tuning.of(style.id to 1)) }
        when {
            before.has(style.id) -> {
                playback.toggleGenre(style.id)
                notes.say(if (before.mix.size == 1) res.getString(R.string.silence) else res.getString(R.string.removed, name), res.getString(R.string.undo), back)
            }
            before.mix.size == Tuning.MAX_STYLES -> notes.say(res.getString(R.string.styles_full), res.getString(R.string.only, name), alone)
            else -> {
                playback.toggleGenre(style.id)
                if (!before.empty) notes.say(res.getString(R.string.leads, name), res.getString(R.string.only, name), alone)
            }
        }
    }

    // The way back to the shares from before a finger took them.
    var shares by remember { mutableStateOf<(() -> Unit)?>(null) }
    fun shift(t: Tuning) {
        if (shares == null) shares = playback.returning()
        playback.drag(t)
    }
    fun settled() {
        val back = shares ?: return
        shares = null
        library.learned()
        playback.settle { leader -> notes.say(res.getString(R.string.leads, res.getString(leader.title)), res.getString(R.string.undo), back) }
    }

    fun start(mood: Mood) {
        focus.clearFocus()
        val before = library.tuning.value
        if (mood.tuning == before) return playback.play()
        val back = playback.returning()
        playback.selectGenres(mood.tuning)
        // Somebody has put that mix together. Do not let one tap destroy it.
        if (before.mix.size > 1 && !known(before)) notes.say(res.getString(R.string.mood_plays, mood.name), res.getString(R.string.mix_back), back)
    }

    fun roll() {
        playback.roll()
        val faces = library.tuning.value.mix.map { catalog.color(it.style) }
        scope.launch { die.roll(faces, still) }
    }

    val desk = Desk(
        catalog, tuning, skilled, pulse.turning && phase.wanted && !still, offer, query, field, typing,
        toggle = ::toggle, start = ::start, open = { open = it },
        forget = { preset ->
            library.delete(preset)
            notes.say(res.getString(R.string.deleted, preset.name), res.getString(R.string.undo)) { library.restore(preset) }
        },
        shift = ::shift, settled = ::settled,
        keep = { sheet = Sheet.Name }.takeIf { tuning.mix.size > 1 && !known(tuning) },
        clear = {
            val back = playback.returning()
            playback.selectGenres(Tuning.EMPTY)
            notes.say(res.getString(R.string.silence), res.getString(R.string.undo), back)
        },
    )

    MusicTheme(lead) {
        BoxWithConstraints(Modifier.fillMaxSize().background(Ink.night)) {
            val wide = maxWidth > 860.dp || maxWidth > 560.dp && maxWidth > maxHeight * 1.15f
            val low = maxHeight < 480.dp
            val rainbow = remember(shelves) { shelves.drop(1).map { it.color to 1f / (shelves.size - 1) } }
            val lit = remember(tuning) { tuning.mix.sortedByDescending { it.weight }.mapNotNull { share -> catalog.style(share.style)?.let { it to share.weight } } }
            val ring: @Composable (Dp, (() -> Unit)?) -> Unit = { size, onClick -> Ring(lit, cast, rainbow, pulse, size, still || sheet != null, onClick) }
            val top: @Composable () -> Unit = { TopBar(playback) { sheet = it } }
            val headline: @Composable (Boolean) -> Unit = { centered -> Headline(piece, phase, tuning.empty, pulse, centered) }
            val timeline: @Composable (Dp) -> Unit = { Timeline(playback, piece, place, colors, { i -> catalog.styles[i].color }, it, pulse.voiced) { sheet = Sheet.Map } }
            val transport: @Composable (Dp) -> Unit = { Transport(playback, phase, piece, tuning.empty, pulse.waiting && phase.wanted, die, it, ::roll) }
            if (wide) {
                val largest = min(maxWidth * 0.42f, maxHeight * 0.5f)
                Backdrop(lead) { Offset(size.width * 0.27f, size.height * 0.34f) to 1f }
                val rows = if (low && typing) 0 else 3
                val reach = rememberReach(0, rows, desk)
                Row(Modifier.fillMaxSize().safeDrawingPadding().padding(horizontal = 20.dp), horizontalArrangement = Arrangement.spacedBy(28.dp)) {
                    Column(Modifier.weight(5f).fillMaxHeight(), horizontalAlignment = Alignment.CenterHorizontally) {
                        top()
                        if (low) Row(Modifier.weight(1f).widthIn(max = 430.dp), Arrangement.spacedBy(14.dp), Alignment.CenterVertically) {
                            BoxWithConstraints(Modifier.weight(2f), contentAlignment = Alignment.Center) { ring(min(maxWidth, maxHeight), reach::toSearch) }
                            Box(Modifier.weight(3f)) { headline(false) }
                        } else {
                            BoxWithConstraints(Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.Center) { ring(min(min(maxWidth, maxHeight), largest), reach::toSearch) }
                            headline(true)
                        }
                        Column(Modifier.widthIn(max = 430.dp).padding(bottom = 10.dp)) {
                            // The buttons stay where they are, with music or without.
                            val tall = if (low) 34.dp else 46.dp
                            if (tuning.empty) Spacer(Modifier.height(tall + 46.dp)) else timeline(tall)
                            transport(if (low) 58.dp else 70.dp)
                        }
                    }
                    Panel(desk, reach, rows, low, notes, Modifier.weight(6f).padding(vertical = 12.dp))
                }
            } else {
                // Nothing chosen yet: a smaller welcome, so that the choice is on the first screen.
                val size = if (tuning.empty) min(maxWidth * 0.42f, maxHeight * 0.185f).coerceIn(124.dp, 190.dp) else min(maxWidth * 0.62f, maxHeight * 0.3f).coerceIn(170.dp, 270.dp)
                Page(desk, lead, notes, top, { ring(size, it) }, {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        headline(true)
                        if (!tuning.empty) timeline(42.dp)
                    }
                }, { if (tuning.empty) 0f else place.value }) { away ->
                    Hearing(if (away) piece?.let { Words.title(res, it) } else null)
                    Box(Modifier.widthIn(max = 420.dp)) { transport(66.dp) }
                }
            }
        }
        when (sheet) {
            Sheet.Map -> {
                // Keep the selected score open even if the player reaches the next song.
                val target = remember { playback.piece.value }
                if (target == null) sheet = null else SongMapSheet(playback, target, { sheet = null }, { bar ->
                    playback.replay(target, bar)
                    sheet = null
                })
            }
            Sheet.Library -> LibrarySheet(playback, notes.host) { sheet = null }
            Sheet.Timer -> TimerSheet(playback) { sheet = null }
            Sheet.About -> AboutSheet { sheet = null }
            Sheet.Name -> {
                val mix = remember { library.tuning.value }
                val name = remember { library.suggestPresetName(Words.mix(res, catalog, Tuning(mix.mix.sortedByDescending { it.weight }.take(2)), percents = false)) }
                NameDialog(name, { candidate -> presets.any { it.name == candidate } }, { sheet = null }) {
                    library.savePreset(it, mix, System.currentTimeMillis())
                    sheet = null
                    notes.say(res.getString(R.string.preset_saved))
                }
            }
            null -> Unit
        }
    }
}

/** What the phone page and the panel of a wide screen share: the mix, everything on offer and what the taps do. */
private class Desk(
    val catalog: Catalog, val tuning: Tuning, val skilled: Boolean, val turning: Boolean, val offer: Offer,
    val query: TextFieldState, val field: MutableInteractionSource, val typing: Boolean,
    val toggle: (Style) -> Unit, val start: (Mood) -> Unit, val open: (Int) -> Unit, val forget: (Preset) -> Unit,
    val shift: (Tuning) -> Unit, val settled: () -> Unit, val keep: (() -> Unit)?, val clear: () -> Unit,
)

/** The mix in [rows] (none on a phone until something is chosen), the search field, the groups and the open shelf. */
private fun LazyGridScope.mixer(desk: Desk, reach: Reach, rows: Int, side: Dp, low: Boolean, cover: @Composable () -> Brush?) {
    if (rows > 0) {
        whole("mix") { MixHeading(desk.tuning.empty, desk.keep, desk.clear) }
        // The tube stays in sight and hides whatever passes below it.
        stickyHeader("tube") {
            val back = cover()
            Box(Modifier.bleed(side).then(if (back == null) Modifier else Modifier.background(back)).padding(start = side, top = 6.dp, end = side, bottom = 8.dp)) {
                Tube(desk.catalog, desk.tuning, desk.turning, desk.shift, desk.settled, desk.toggle, reach::toSearch)
            }
        }
        whole("coach") { Coach(desk.catalog, desk.tuning, desk.skilled) }
    }
    whole("search") { Search(desk.query, stringResource(R.string.styles_search, desk.catalog.styles.size), Modifier.padding(top = 4.dp), desk.field) }
    if (!desk.offer.searching) whole("groups") { Groups(desk.offer.shelves, desk.offer.open, desk.tuning, low) { desk.open(it); reach.reveal() } }
    picker(desk.offer, desk.tuning, Choice(
        toggle = { reach.hold(); desk.toggle(it) },
        play = { reach.hold(); desk.start(it) },
        forget = desk.forget,
        onward = { desk.open((desk.offer.open + 1) % desk.offer.shelves.size); reach.toSearch() },
    ))
}

/** Height of the tube with its margins. */
private val STICK = 62.dp

/** Moves the page. [above] = the items over the mix, [rows] = the items of the mix itself. */
private class Reach(val grid: LazyGridState, private val scope: CoroutineScope, private val above: Int, private var rows: Int, density: Density) {
    private val stick = with(density) { STICK.roundToPx() }
    private val top = with(density) { 60.dp.roundToPx() }
    private val shelf = with(density) { 220.dp.roundToPx() }
    private var place: Pair<Int, Int>? = null
    private val search get() = above + rows
    private val covered get() = if (rows > 0) stick else 0

    /** The search field right below the tube, the groups and the shelf under it. */
    fun toSearch() {
        scope.launch { grid.animateScrollToItem(search, -covered) }
    }

    fun found() = grid.requestScrollToItem(search, -covered)

    /** Whoever opens a group wants to see what is in it. The groups themselves stay in sight. */
    fun reveal() {
        val view = grid.layoutInfo
        val groups = view.visibleItemsInfo.find { it.key == "groups" } ?: return
        val hidden = groups.offset.y + groups.size.height + shelf - (view.viewportEndOffset - view.afterContentPadding)
        val way = minOf(hidden, groups.offset.y - covered)
        if (way > 0) scope.launch { grid.animateScrollBy(way.toFloat()) }
    }

    /** What was tapped stays under the finger when the mix above it comes or goes. At the top of the page the player should be seen instead. */
    fun hold() {
        if (grid.firstVisibleItemIndex == 0 && grid.firstVisibleItemScrollOffset < top) return
        place = grid.layoutInfo.visibleItemsInfo.lastOrNull { it.index > search }?.let { it.index to it.offset.y }
    }

    fun settle(now: Int) {
        val moved = now - rows
        rows = now
        val (index, y) = place ?: return
        place = null
        if (moved != 0) grid.requestScrollToItem((index + moved).coerceAtLeast(0), -y)
    }
}

@OptIn(ExperimentalLayoutApi::class, ExperimentalFoundationApi::class)
@Composable
private fun rememberReach(above: Int, rows: Int, desk: Desk): Reach {
    // The default row cache of Compose 1.13 gives a stuck header the row -1 and then crashes on it (keepAroundItems).
    // The older way of preparing rows copes with that.
    @Suppress("DEPRECATION")
    val grid = rememberLazyGridState(prefetchStrategy = remember { LazyGridPrefetchStrategy() })
    val scope = rememberCoroutineScope()
    val density = LocalDensity.current
    val reach = remember(grid, density) { Reach(grid, scope, above, rows, density) }
    SideEffect { reach.settle(rows) }
    val focus = LocalFocusManager.current
    LaunchedEffect(reach, desk.typing) { if (desk.typing) reach.toSearch() else focus.clearFocus() }
    LaunchedEffect(reach) { snapshotFlow { desk.query.text.toString() }.drop(1).collect { if (it.isNotEmpty()) reach.found() } }
    return reach
}

/** The right half of a wide screen. */
@Composable
private fun Panel(desk: Desk, reach: Reach, rows: Int, low: Boolean, notes: Notes, modifier: Modifier) {
    val shape = RoundedCornerShape(28.dp)
    Box(modifier.clip(shape).background(Ink.sheet).border(1.dp, Ink.line, shape).imePadding()) {
        LazyVerticalGrid(
            GridCells.Adaptive(88.dp), Modifier.fillMaxSize(), reach.grid, PaddingValues(start = 22.dp, top = if (low) 4.dp else 12.dp, end = 22.dp, bottom = 22.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) { mixer(desk, reach, rows, 22.dp, low) { cover(Ink.sheet) } }
        SnackbarHost(notes.host, Modifier.align(Alignment.BottomCenter).padding(bottom = 14.dp)) { Note(it) }
    }
}

/** A phone held upright: everything on one page, the buttons at the bottom. [done] = the played part of the piece. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun BoxScope.Page(
    desk: Desk, lead: Color, notes: Notes, top: @Composable () -> Unit, ring: @Composable (() -> Unit) -> Unit, song: @Composable () -> Unit,
    done: () -> Float, bar: @Composable (Boolean) -> Unit,
) {
    val rows = if (desk.tuning.empty) 0 else 3
    val reach = rememberReach(3, rows, desk)
    val grid = reach.grid
    val density = LocalDensity.current
    val clock = WindowInsets.safeDrawing.only(WindowInsetsSides.Top)
    val stuck by remember(grid, rows) { derivedStateOf { rows > 0 && grid.firstVisibleItemIndex >= 4 } }
    Backdrop(lead) {
        val at = grid.layoutInfo.visibleItemsInfo.find { it.key == "ring" }
        if (at == null) Offset.Zero to 0f
        else Offset(size.width / 2, clock.getTop(this) + at.offset.y + at.size.height / 2f) to (1 + at.offset.y / at.size.height.toFloat()).coerceIn(0f, 1f)
    }
    LazyVerticalGrid(
        GridCells.Adaptive(74.dp),
        Modifier.align(Alignment.TopCenter).widthIn(max = 640.dp).windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Top + WindowInsetsSides.Horizontal)).imePadding(),
        grid, PaddingValues(start = 16.dp, end = 16.dp, bottom = if (desk.typing) 16.dp else 190.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        whole("head") { top() }
        whole("ring") { ring(reach::toSearch) }
        whole("song") { song() }
        // The glow of the page stays visible around the tube until something passes below it.
        mixer(desk, reach, rows, 16.dp, low = false) { if (stuck) cover(Ink.night) else null }
    }
    // Whatever leaves the page fades away below the clock.
    Canvas(Modifier.matchParentSize().clearAndSetSemantics { }) {
        val from = clock.getTop(this).toFloat()
        val end = from + 24.dp.toPx()
        val shown = if (stuck) 0f else if (grid.firstVisibleItemIndex > 0) 1f else (grid.firstVisibleItemScrollOffset / 24.dp.toPx()).coerceAtMost(1f)
        drawRect(Brush.verticalGradient(from / end to Ink.night, 1f to Color.Transparent, endY = end), size = Size(size.width, end), alpha = shown)
    }
    val away by remember(grid) { derivedStateOf { grid.firstVisibleItemIndex > 2 || grid.firstVisibleItemIndex == 2 && grid.firstVisibleItemScrollOffset > with(density) { 24.dp.toPx() } } }
    Column(Modifier.align(Alignment.BottomCenter).fillMaxWidth().then(if (desk.typing) Modifier.imePadding() else Modifier), horizontalAlignment = Alignment.CenterHorizontally) {
        SnackbarHost(notes.host, Modifier.padding(bottom = 12.dp)) { Note(it) }
        if (!desk.typing) Column(
            Modifier.fillMaxWidth().background(Ink.bar).drawBehind {
                val thin = 2.dp.toPx()
                drawRect(Ink.line, size = Size(size.width, thin))
                drawRect(lead, size = Size(size.width * done(), thin))
            }.windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom + WindowInsetsSides.Horizontal)).padding(start = 20.dp, top = 10.dp, end = 20.dp, bottom = 8.dp),
            horizontalAlignment = Alignment.CenterHorizontally,
        ) { bar(away) }
    }
}

private fun cover(back: Color) = Brush.verticalGradient(0f to back, 0.86f to back, 1f to back.copy(alpha = 0f))

/** Wider than the column by [side] on both sides. */
private fun Modifier.bleed(side: Dp) = layout { measurable, constraints ->
    val extra = side.roundToPx()
    val placed = measurable.measure(constraints.copy(minWidth = constraints.maxWidth + 2 * extra, maxWidth = constraints.maxWidth + 2 * extra))
    layout(constraints.maxWidth, placed.height) { placed.place(-extra, 0) }
}

/** The leading genre colours the whole room. [place] = the middle of the glow and its strength. */
@Composable
private fun BoxScope.Backdrop(lead: Color, place: DrawScope.() -> Pair<Offset, Float>) = Canvas(Modifier.matchParentSize().clearAndSetSemantics { }) {
    val (at, strength) = place()
    if (strength <= 0) return@Canvas
    val r = size.height * 0.6f
    withTransform({ scale((size.width * 1.1f / r).coerceAtMost(1.3f), 1f, at) }) {
        drawCircle(Brush.radialGradient(listOf(lead.copy(alpha = 0.16f * strength), Color.Transparent), at, r), r, at)
    }
}

@Composable
private fun TopBar(playback: Playback, open: (Sheet) -> Unit) {
    val timer by playback.timer.collectAsStateWithLifecycle()
    Row(Modifier.fillMaxWidth().padding(top = 4.dp), verticalAlignment = Alignment.CenterVertically) {
        Box(Modifier.size(36.dp).clip(RoundedCornerShape(11.dp)), contentAlignment = Alignment.Center) {
            for (layer in listOf(R.drawable.ic_launcher_background, R.drawable.ic_launcher_foreground)) Image(painterResource(layer), null, Modifier.requiredSize(54.dp))
        }
        BasicText(
            stringResource(R.string.app_name).replace(' ', '\n'), Modifier.weight(1f).padding(start = 9.dp).semantics { heading() },
            style = TextStyle(color = Ink.paper, fontFamily = Loud, fontWeight = FontWeight.SemiBold, lineHeight = 1.15.em),
            autoSize = TextAutoSize.StepBased(minFontSize = 8.sp, maxFontSize = 13.5.sp, stepSize = 0.5.sp), maxLines = 2,
        )
        Door(Icons.Library, stringResource(R.string.library), { open(Sheet.Library) })
        Door(Icons.Moon, stringResource(R.string.timer_short), { open(Sheet.Timer) }, lit = timer != null)
        Door(Icons.Info, stringResource(R.string.more), { open(Sheet.About) })
    }
}

/** A picture with its name, so that nobody has to guess. [lit] = something is on behind it. */
@Composable
private fun Door(icon: ImageVector, name: String, onClick: () -> Unit, lit: Boolean = false) {
    val tint = if (lit) MaterialTheme.colorScheme.primary else Ink.paper
    Column(
        Modifier.width(62.dp).heightIn(min = 48.dp).clip(RoundedCornerShape(16.dp)).clickable(role = Role.Button, onClick = onClick).padding(horizontal = 2.dp, vertical = 5.dp),
        Arrangement.spacedBy(3.dp, Alignment.CenterVertically), Alignment.CenterHorizontally,
    ) {
        Icon(icon, null, Modifier.size(20.dp), tint = tint)
        Caption(name, if (lit) tint else Ink.quiet)
    }
}

/** A name below a picture: small, on one line, narrower rather than cut. */
@Composable
private fun Caption(text: String, color: Color, modifier: Modifier = Modifier) = BasicText(
    text, modifier, style = TextStyle(color = color, fontFamily = Plain, fontWeight = FontWeight.Bold, textAlign = TextAlign.Center),
    autoSize = TextAutoSize.StepBased(minFontSize = 7.sp, maxFontSize = 11.5.sp, stepSize = 0.5.sp), maxLines = 1,
)

/** The ring with the chosen genres inside. Without any it goes through the colours of all the groups and slowly turns. */
@Composable
private fun Ring(lit: List<Pair<Style, Float>>, cast: Cast?, rainbow: List<Pair<Color, Float>>, pulse: Pulse, size: Dp, still: Boolean, onClick: (() -> Unit)?) {
    val ribbon = remember { Ribbon() }
    // The leader's arc is on the left and the guest's on the right, like their signs.
    val arcs = if (cast == null) lit else lit.sortedBy { (style) -> if (style == cast.guest) 0 else if (style == cast.leader) 2 else 1 }
    val colors = if (arcs.isEmpty()) rainbow else arcs.map { (style, share) -> style.color to share }
    val styles = lit.map { it.first }
    val two = cast?.takeIf { it.leader in styles && it.guest in styles }
    val label = stringResource(R.string.pick)
    var angle by remember { mutableFloatStateOf(0f) }
    if (lit.isEmpty() && !still) WhileResumedEffect {
        while (true) {
            delay(FRAME_MS)
            angle = (angle + 0.2f) % 360
        }
    }
    Box(Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) {
        Box(
            Modifier.size(size).clip(CircleShape).clickable(
                remember { MutableInteractionSource() }, null, enabled = onClick != null, onClickLabel = label, role = Role.Button,
            ) { onClick?.invoke() },
            contentAlignment = Alignment.Center,
        ) {
            Canvas(Modifier.matchParentSize().graphicsLayer { rotationZ = if (lit.isEmpty()) angle else 0f }.clearAndSetSemantics { }) {
                pulse.frame
                ribbon.mix(colors, if (two == null) -1 else colors.lastIndex, if (two == null) -1 else 0)
                drawIntoCanvas { ribbon.draw(it.nativeCanvas, center.x, center.y, this.size.width, pulse.dance) }
            }
            if (two == null) Names(styles, size) else Duo(two, styles - listOf(two.leader, two.guest), pulse, size)
        }
    }
}

/** A name in the ring. Sizes follow the ring, not the system font size. Otherwise the names would run into the ribbon. */
@Composable
private fun Label(text: String, color: Color, high: Dp, lines: Int, least: Float = 0.62f) {
    val letters = with(LocalDensity.current) { high.toSp() }
    BasicText(
        text,
        style = TextStyle(color = color, fontFamily = Loud, fontWeight = FontWeight.SemiBold, textAlign = TextAlign.Center, lineBreak = LineBreak.Heading, letterSpacing = letters * -0.03f),
        autoSize = TextAutoSize.StepBased(minFontSize = letters * least, maxFontSize = letters, stepSize = letters * 0.04f), maxLines = lines,
    )
}

private fun bright(color: Color) = lerp(color, Color.White, 0.38f)

/** Who leads and who visits. Their signs move with their own notes. Those who wait for their piece are below. */
@Composable
private fun Duo(cast: Cast, later: List<Style>, pulse: Pulse, ring: Dp) {
    val both = listOf(cast.leader to cast.leader.color, cast.guest to apart(cast.leader.color, cast.guest.color))
    // In a small ring nobody could read them. The signs are enough there.
    val small = ring < 157.dp
    val said = TextStyle(color = Ink.quiet, fontFamily = Plain, fontWeight = FontWeight.Bold, fontSize = with(LocalDensity.current) { max(10.5.dp, ring * 0.036f).toSp() })
    Column(Modifier.width(ring * 0.62f), Arrangement.spacedBy(ring * 0.012f), Alignment.CenterHorizontally) {
        Row(horizontalArrangement = Arrangement.spacedBy(ring * 0.06f), verticalAlignment = Alignment.Bottom) {
            both.forEachIndexed { i, (style, color) ->
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    val part = if (i == 0) 0.23f else 0.18f
                    Sign(style.id, color, Modifier.size(ring * if (small) part * 1.2f else part).graphicsLayer {
                        pulse.frame
                        scaleX = 1 + 0.16f * pulse.dance.flash[i]
                        scaleY = scaleX
                    }, lit = true)
                    if (!small) BasicText(stringResource(if (i == 0) R.string.leader else R.string.guest), style = said, maxLines = 1)
                }
            }
        }
        if (!small) Column(horizontalAlignment = Alignment.CenterHorizontally) {
            both.forEachIndexed { i, (style, color) -> Label(stringResource(style.title), bright(color), ring * if (i == 0) 0.06f else 0.054f, 1) }
        }
        if (!small && later.isNotEmpty()) Row(horizontalArrangement = Arrangement.spacedBy(ring * 0.016f), verticalAlignment = Alignment.CenterVertically) {
            BasicText(stringResource(R.string.later), style = said, maxLines = 1)
            for (style in later) Sign(style.id, style.color, Modifier.size(ring * 0.08f).alpha(0.62f), lit = true)
        }
    }
}

/** The chosen genres where nobody leads: a single one, or a piece from before there were guests. */
@Composable
private fun Names(styles: List<Style>, ring: Dp) {
    val count = styles.size
    fun share(of: Float) = ring * of
    val high = share(when (count) { 0 -> 0.082f; 1 -> 0.07f; 2, 3 -> 0.054f; 4 -> 0.049f; else -> 0.046f })
    val small = high < 8.5.dp
    Column(Modifier.width(share(if (count == 0) 0.54f else 0.6f)), Arrangement.spacedBy(share(0.026f)), Alignment.CenterHorizontally) {
        for (row in if (small && count > 3) styles.chunked(3) else listOf(styles)) Row(horizontalArrangement = Arrangement.spacedBy(share(if (small || count < 4) 0.03f else 0.02f))) {
            val one = share(when (count) { 1 -> if (small) 0.4f else 0.28f; 2 -> if (small) 0.25f else 0.19f; 3 -> if (small) 0.19f else 0.13f; 4 -> if (small) 0.17f else 0.105f; else -> if (small) 0.17f else 0.09f })
            for (style in row) Sign(style.id, style.color, Modifier.size(one), lit = true)
        }
        if (small && count == 0) Sign("", Ink.paper, Modifier.size(share(0.36f)))
        if (!small) Column(horizontalAlignment = Alignment.CenterHorizontally) {
            if (count == 0) Label(stringResource(R.string.ask), Ink.paper, high, 3)
            for (style in styles) Label(stringResource(style.title), bright(style.color), high, if (count == 1) 2 else 1)
        }
    }
}

/** The title and what is going on. */
@Composable
private fun Headline(piece: Piece?, phase: Phase, empty: Boolean, pulse: Pulse, centered: Boolean) {
    val res = LocalResources.current
    val align = if (centered) TextAlign.Center else TextAlign.Start
    Column(Modifier.fillMaxWidth(), horizontalAlignment = if (centered) Alignment.CenterHorizontally else Alignment.Start) {
        val title = if (empty) stringResource(R.string.pick) else piece?.let { Words.title(res, it) } ?: stringResource(if (phase.wanted) R.string.now_composing else R.string.now_ready)
        Text(title, Modifier.semantics { liveRegion = LiveRegionMode.Polite }, style = MaterialTheme.typography.titleLarge.copy(lineBreak = LineBreak.Heading), textAlign = align, maxLines = if (centered) 1 else 2, overflow = TextOverflow.Ellipsis)
        val facts = pulse.facts
        val line = when {
            empty -> stringResource(R.string.silence_hint)
            phase == Phase.Interrupted -> stringResource(R.string.now_interrupted)
            phase.wanted && pulse.waiting -> stringResource(R.string.now_loading)
            piece == null -> if (phase.wanted) "" else stringResource(R.string.tap_play)
            facts == null -> ""
            else -> {
                val chord = ChordCue.label(facts.chord, res.getBoolean(R.bool.english_titles))
                listOf(stringResource(Words.section(facts.section)), "${facts.bpm} BPM", if (chord.isEmpty()) "" else stringResource(R.string.chord_now, chord)).filter { it.isNotEmpty() }.joinToString(" · ")
            }
        }
        Text(
            line, Modifier.widthIn(max = 330.dp).padding(top = 3.dp), color = Ink.quiet, textAlign = align, maxLines = if (empty || !centered) 3 else 1, overflow = TextOverflow.Ellipsis,
            style = MaterialTheme.typography.bodyMedium.copy(lineBreak = LineBreak.Heading),
        )
    }
}

/** Where the piece is, or where the finger wants it. */
@Stable
private class Place(private val pulse: Pulse, private val known: Boolean) {
    var map by mutableStateOf<SongMap?>(null)

    /** The requested position holds until the jump reaches the speaker. */
    var wanted by mutableStateOf<Float?>(null)

    val value: Float
        get() {
            val score = map
            return when {
                !known -> 0f
                wanted != null -> wanted!!
                score != null -> (score.time(pulse.bar) + pulse.inBar * (score.time(pulse.bar + 1) - score.time(pulse.bar))) / score.durationMs
                else -> (pulse.bar + pulse.inBar) / pulse.bars.coerceAtLeast(1)
            }.coerceIn(0f, 1f)
        }

    fun clock(share: Float) = map?.let { Words.duration((share * it.durationMs).toLong()) } ?: "–:––"
}

@Composable
private fun rememberPlace(playback: Playback, piece: Piece?, pulse: Pulse): Place {
    val number by playback.number.collectAsStateWithLifecycle()
    val place = remember(piece?.seed) { Place(pulse, piece != null) }
    LaunchedEffect(piece) { place.map = piece?.let { playback.map(it) } }
    LaunchedEffect(place, number) { place.wanted = null }
    return place
}

/** Scrub locally, and ask the composer to seek only when the touch ends. */
@Composable
private fun Timeline(
    playback: Playback, piece: Piece?, place: Place, colors: List<Pair<Color, Float>>, genre: (Int) -> Color, tall: Dp, voiced: Boolean, openMap: () -> Unit,
) {
    val elapsed by remember(place) { derivedStateOf { place.clock(place.value) } }
    val length = place.clock(1f)
    Column(Modifier.widthIn(max = 430.dp).padding(top = 6.dp)) {
        Wave(place.map, { place.value }, stringResource(R.string.seek), "$elapsed / $length", colors, genre, tall, { place.wanted = it }, {
            val map = place.map
            val target = place.wanted
            if (map != null && target != null && piece != null) playback.replay(piece, map.barAt((target * map.durationMs).toLong())) else place.wanted = null
        }, enabled = piece != null)
        Row(Modifier.fillMaxWidth(), Arrangement.SpaceBetween, Alignment.CenterVertically) {
            val style = MaterialTheme.typography.bodySmall
            Text(elapsed, Modifier.width(52.dp).clearAndSetSemantics { }, color = Ink.quiet, style = style)
            Row(verticalAlignment = Alignment.CenterVertically) {
                if (voiced && piece != null) VoiceSwitch(playback)
                Row(
                    Modifier.height(40.dp).clip(RoundedCornerShape(20.dp)).clickable(enabled = piece != null, role = Role.Button, onClickLabel = stringResource(R.string.open_map), onClick = openMap)
                        .padding(horizontal = if (voiced) 11.dp else 14.dp),
                    Arrangement.spacedBy(7.dp), Alignment.CenterVertically,
                ) {
                    val tint = if (piece != null) Ink.quiet else Ink.quiet.copy(alpha = 0.35f)
                    Icon(Icons.Map, null, Modifier.size(17.dp), tint = tint)
                    Text(stringResource(R.string.map_button), color = tint, style = MaterialTheme.typography.labelMedium, maxLines = 1)
                }
            }
            Text(length, Modifier.width(52.dp).clearAndSetSemantics { }, color = Ink.quiet, style = style, textAlign = TextAlign.End)
        }
    }
}

/** The lit microphone says that somebody raps or sings in this song. A tap leaves the band alone, the song goes on. */
@Composable
private fun VoiceSwitch(playback: Playback) {
    val on by playback.library.voices.collectAsStateWithLifecycle()
    val label = stringResource(if (on) R.string.voice_off else R.string.voice_on)
    val glow by animateColorAsState(if (on) MaterialTheme.colorScheme.primary.copy(alpha = 0.3f) else Color.Transparent, label = "voice")
    val tint = if (on) Ink.paper else Ink.quiet
    Row(
        Modifier.height(34.dp).clip(RoundedCornerShape(17.dp)).background(glow).toggleable(on, role = Role.Switch, onValueChange = playback::sing)
            .semantics(mergeDescendants = true) { contentDescription = label }.padding(start = 10.dp, end = 13.dp),
        Arrangement.spacedBy(6.dp), Alignment.CenterVertically,
    ) {
        Icon(if (on) Icons.Voice else Icons.Silent, null, Modifier.size(18.dp), tint = tint)
        Text(stringResource(R.string.voice), Modifier.clearAndSetSemantics { }, color = tint, style = MaterialTheme.typography.labelMedium, maxLines = 1)
    }
}

/** What plays, once its title has scrolled away. */
@Composable
private fun Hearing(title: String?) {
    var last by remember { mutableStateOf("") }
    if (title != null) last = title
    AnimatedVisibility(title != null) {
        Text(last, Modifier.height(26.dp).padding(bottom = 6.dp).clearAndSetSemantics { }, style = MaterialTheme.typography.labelMedium, maxLines = 1, overflow = TextOverflow.Ellipsis)
    }
}

/** Dice, previous, play, next, heart: the same order, shape and names as on the web. */
@Composable
private fun Transport(playback: Playback, phase: Phase, piece: Piece?, empty: Boolean, waiting: Boolean, die: Die, middle: Dp, onRoll: () -> Unit) {
    val favourites by playback.library.favourites.collectAsStateWithLifecycle()
    val history by playback.library.history.collectAsStateWithLifecycle()
    val liked = piece?.let { song -> favourites.any { it.sameVersion(song) } } == true
    val lead = MaterialTheme.colorScheme.primary
    // The buttons share one line, the names hang below it.
    fun Modifier.level(size: Dp) = padding(top = (middle - size).coerceAtLeast(0.dp) / 2)
    Row(Modifier.fillMaxWidth(), Arrangement.SpaceBetween, Alignment.Top) {
        // The die is bigger than the place it takes, so that it can jump.
        Named(stringResource(R.string.chance), stringResource(R.string.inspire), onRoll, Modifier.level(NAMED)) { die.Picture(Modifier.offset(y = (-5).dp).requiredSize(76.dp)) }
        RoundButton(Icons.Previous, stringResource(R.string.previous_piece), { playback.previous() }, Modifier.level(52.dp), size = 52.dp, picture = 27.dp, enabled = piece != null || history.isNotEmpty())
        val label = stringResource(if (phase.wanted) R.string.pause else R.string.play)
        Box(contentAlignment = Alignment.Center) {
            val glow = if (empty) Ink.paper.copy(alpha = 0.3f) else lead.copy(alpha = 0.42f)
            Box(
                Modifier.size(middle).drawBehind { drawCircle(Brush.radialGradient(0.45f to glow, 1f to Color.Transparent, radius = size.width), size.width) }
                    .clip(CircleShape).background(Ink.paper).clickable(role = Role.Button, onClickLabel = label) { if (empty) onRoll() else playback.toggle() }.semantics { contentDescription = label },
                contentAlignment = Alignment.Center,
            ) { Icon(if (phase.wanted) Icons.Pause else Icons.Play, null, Modifier.size(34.dp), tint = Color(0xFF101018)) }
            if (waiting) CircularProgressIndicator(Modifier.requiredSize(middle + 12.dp).clearAndSetSemantics { }, color = lead, strokeWidth = 2.5.dp, trackColor = Color.Transparent)
        }
        RoundButton(Icons.Next, stringResource(R.string.next_piece), { playback.next() }, Modifier.level(52.dp), size = 52.dp, picture = 27.dp, enabled = !empty)
        Named(
            stringResource(if (liked) R.string.saved else R.string.save), stringResource(if (liked) R.string.favourite_remove else R.string.favourite_add),
            { playback.favourite() }, Modifier.level(NAMED), enabled = piece != null,
        ) { Icon(if (liked) Icons.HeartFull else Icons.Heart, null, Modifier.size(27.dp), tint = if (liked) Ink.love else Ink.paper) }
    }
}

private val NAMED = 52.dp

@Composable
private fun Named(name: String, label: String, onClick: () -> Unit, modifier: Modifier, enabled: Boolean = true, picture: @Composable () -> Unit) = Column(
    modifier.width(60.dp).graphicsLayer { alpha = if (enabled) 1f else 0.35f }
        .clickable(remember { MutableInteractionSource() }, ripple(bounded = false, radius = 36.dp), enabled = enabled, role = Role.Button, onClickLabel = label, onClick = onClick)
        .semantics(mergeDescendants = true) { contentDescription = label },
    horizontalAlignment = Alignment.CenterHorizontally,
) {
    Box(Modifier.size(NAMED), contentAlignment = Alignment.Center) { picture() }
    Caption(name, Ink.quiet, Modifier.clearAndSetSemantics { })
}

/** A short message with a way back. The next one replaces it at once. */
@Stable
private class Notes(private val scope: CoroutineScope, private val patience: (Long, Boolean) -> Long) {
    val host = SnackbarHostState()
    private var last: Job? = null

    fun say(text: String, label: String? = null, action: () -> Unit = {}) {
        last?.cancel()
        last = scope.launch {
            val time = patience(if (label == null) 2600L else 5500L, label != null)
            if (withTimeoutOrNull(time) { host.showSnackbar(text, label, duration = SnackbarDuration.Indefinite) } == SnackbarResult.ActionPerformed) action()
        }
    }
}

@Composable
private fun rememberNotes(): Notes {
    val scope = rememberCoroutineScope()
    // Whoever needs more time to read sets it in Android.
    val access = LocalAccessibilityManager.current
    return remember(scope, access) { Notes(scope) { time, control -> access?.calculateRecommendedTimeoutMillis(time, containsText = true, containsControls = control) ?: time } }
}

@Composable
private fun Note(data: SnackbarData) = Box(Modifier.fillMaxWidth().padding(horizontal = 16.dp), contentAlignment = Alignment.Center) {
    val shape = RoundedCornerShape(23.dp)
    Row(Modifier.heightIn(min = 46.dp).clip(shape).background(Ink.paper).padding(start = 18.dp), verticalAlignment = Alignment.CenterVertically) {
        val label = data.visuals.actionLabel
        Text(data.visuals.message, Modifier.weight(1f, fill = false).padding(top = 8.dp, end = if (label == null) 18.dp else 0.dp, bottom = 8.dp), color = Ink.night, style = MaterialTheme.typography.labelLarge)
        if (label != null) Box(Modifier.heightIn(min = 46.dp).clickable(role = Role.Button) { data.performAction() }.padding(start = 14.dp, end = 18.dp), contentAlignment = Alignment.Center) {
            Text(label, color = Color(0xFFA1106A), style = MaterialTheme.typography.labelLarge, fontWeight = FontWeight.ExtraBold)
        }
    }
}
