package cz.garon.musicgenerator.ui

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.animateColorAsState
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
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
import androidx.compose.foundation.layout.navigationBarsPadding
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
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyGridItemScope
import androidx.compose.foundation.lazy.grid.LazyGridScope
import androidx.compose.foundation.lazy.grid.LazyGridState
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.rememberLazyGridState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.TextAutoSize
import androidx.compose.foundation.text.input.TextFieldState
import androidx.compose.foundation.text.input.clearText
import androidx.compose.foundation.text.input.rememberTextFieldState
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.SideEffect
import androidx.compose.runtime.derivedStateOf
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.runtime.snapshotFlow
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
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
import androidx.compose.ui.layout.layout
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
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.min
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.ChordCue
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.SongMap
import cz.garon.musicgenerator.model.Tuning
import kotlinx.coroutines.flow.drop
import kotlinx.coroutines.launch

private enum class Sheet { Library, Timer, About, Map }

/** One page: the ribbon with the lit genres, the piece, the mix and all the genres. The buttons stay at hand. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
fun PlayerScreen(playback: Playback, still: Boolean) {
    val tuning by playback.library.tuning.collectAsStateWithLifecycle()
    val phase by playback.phase.collectAsStateWithLifecycle()
    val piece by playback.piece.collectAsStateWithLifecycle()
    val catalog = playback.catalog
    val lit = remember(tuning) { tuning.mix.sortedByDescending { it.weight }.mapNotNull { s -> catalog.style(s.style)?.let { it to s.weight } } }
    val lead by animateColorAsState(lit.firstOrNull()?.first?.color ?: Ink.unlit, label = "lead")
    var sheet by rememberSaveable { mutableStateOf<Sheet?>(null) }
    val query = rememberTextFieldState()
    val pulse = rememberPulse(playback, phase == Phase.Playing || phase == Phase.Loading, still, covered = sheet != null)
    val snack = remember { SnackbarHostState() }
    val die = remember { Die() }
    val scope = rememberCoroutineScope()
    val res = LocalResources.current
    val all = remember(catalog) { shelves(catalog) }
    val wanted = query.text.toString()
    val shown = remember(all, wanted, res.configuration.locales[0]) { all.matching(wanted) { res.getString(it) } }

    /** False = there is no room for a sixth genre. */
    fun toggle(style: Style): Boolean {
        val now = playback.library.tuning.value
        val room = now.has(style.id) || now.mix.size < Tuning.MAX_STYLES
        if (room) playback.toggleGenre(style.id) else scope.launch {
            snack.currentSnackbarData?.dismiss()
            snack.showSnackbar(res.getString(R.string.styles_full))
        }
        return room
    }

    fun roll() {
        playback.roll()
        val colors = playback.library.tuning.value.mix.map { catalog.color(it.style) }
        scope.launch { die.roll(colors, still) }
    }

    MusicTheme(lead) {
        BoxWithConstraints(Modifier.fillMaxSize().background(Ink.night)) {
            val wide = maxWidth > 860.dp || maxWidth > 560.dp && maxWidth > maxHeight * 1.15f
            val low = maxHeight < 480.dp
            val offer = Offer(playback, tuning, all, shown, query, ::toggle)
            val top: @Composable () -> Unit = { TopBar(playback) { sheet = it } }
            val song: @Composable () -> Unit = { Song(playback, piece, phase, tuning.empty, pulse, lead) { sheet = Sheet.Map } }
            val transport: @Composable (Dp) -> Unit = { Transport(playback, phase, piece, tuning.empty, die, it, ::roll) }
            if (wide) {
                val largest = min(maxWidth * 0.42f, maxHeight * 0.5f)
                Backdrop(lead) { Offset(size.width * 0.27f, size.height * 0.34f) to 1f }
                Row(Modifier.fillMaxSize().safeDrawingPadding().padding(horizontal = 20.dp), horizontalArrangement = Arrangement.spacedBy(28.dp)) {
                    Column(Modifier.weight(5f).fillMaxHeight(), horizontalAlignment = Alignment.CenterHorizontally) {
                        top()
                        BoxWithConstraints(Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.Center) {
                            Ring(lit, pulse, min(min(maxWidth, maxHeight), largest))
                        }
                        Column(Modifier.widthIn(max = 430.dp).padding(bottom = 10.dp)) {
                            song()
                            transport(if (low) 58.dp else 70.dp)
                        }
                    }
                    Mixer(offer, low, Modifier.weight(6f).padding(vertical = 12.dp))
                }
            } else {
                val size = min(maxWidth * 0.84f, maxHeight * 0.4f).coerceIn(200.dp, 340.dp)
                Page(offer, lead, top, { onClick -> Ring(lit, pulse, size, onClick) }, song) { away ->
                    val title = piece?.let { Words.title(res, it) }
                    Hearing(away && title != null && !low, title.orEmpty(), lit.map { it.first })
                    Box(Modifier.widthIn(max = 420.dp)) { transport(66.dp) }
                }
            }
            SnackbarHost(snack, Modifier.align(Alignment.BottomCenter).navigationBarsPadding().padding(bottom = 100.dp)) { Note(it.visuals.message) }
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
            Sheet.Library -> LibrarySheet(playback, tuning, snack) { sheet = null }
            Sheet.Timer -> TimerSheet(playback) { sheet = null }
            Sheet.About -> AboutSheet { sheet = null }
            null -> Unit
        }
    }
}

/** The mix and the genres to choose from. [toggle] returns false when a genre did not fit in. */
private class Offer(
    val playback: Playback, val tuning: Tuning, val all: List<Shelf>, val shown: List<Shelf>, val query: TextFieldState, val toggle: (Style) -> Boolean,
) {
    /** The heading and a row for each lit genre. */
    val rows = if (tuning.empty) 0 else tuning.mix.size + 1
    val count = playback.catalog.styles.size

    /** The place of a shelf among all the shelves. */
    fun start(shelf: Shelf) = all.takeWhile { it.name != shelf.name }.sumOf { it.styles.size + 1 }

    fun clear() = playback.selectGenres(Tuning.EMPTY)

    fun mix(scope: LazyGridScope) = with(scope) {
        if (tuning.empty) return@with
        whole("mix") { MixHeading(tuning, ::clear) }
        for (i in tuning.mix.indices) whole("row ${tuning.mix[i].style}") { MixRow(playback, tuning, i, Modifier.animateItem()) }
    }
}

private fun LazyGridScope.whole(key: String, content: @Composable LazyGridItemScope.() -> Unit) = item(key, { GridItemSpan(maxLineSpan) }, content = content)

/** The tapped tile stays under the finger while a row above it comes or goes. */
private class Hold(private val grid: LazyGridState, private var rows: Int) {
    private var place: Pair<Int, Int>? = null

    fun tile(key: String) {
        place = grid.layoutInfo.visibleItemsInfo.find { it.key == key }?.let { it.index to it.offset.y }
    }

    fun settle(now: Int) {
        val moved = now - rows
        rows = now
        val (index, y) = place ?: return
        place = null
        if (moved != 0) grid.requestScrollToItem((index + moved).coerceAtLeast(0), -y)
    }
}

@Composable
private fun rememberHold(grid: LazyGridState, rows: Int): Hold {
    val hold = remember(grid) { Hold(grid, rows) }
    SideEffect { hold.settle(rows) }
    return hold
}

/** The right half of a wide screen. On a [low] one the mix scrolls with the genres, otherwise it stays below them. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun Mixer(offer: Offer, low: Boolean, modifier: Modifier) {
    val grid = rememberLazyGridState()
    val scope = rememberCoroutineScope()
    val shape = RoundedCornerShape(28.dp)
    val rows = if (low) offer.rows else 0
    val hold = rememberHold(grid, rows)
    Column(modifier.clip(shape).background(Ink.sheet).border(1.dp, Ink.line, shape).imePadding()) {
        val here by remember { derivedStateOf { grid.shelf() } }
        Find(offer.query, offer.count, offer.all, here, { shelf ->
            offer.query.clearText()
            scope.launch { grid.animateScrollToItem(rows + offer.start(shelf)) }
        }, Modifier.padding(start = 20.dp, top = 16.dp, end = 20.dp, bottom = 6.dp))
        LazyVerticalGrid(
            GridCells.Adaptive(88.dp), Modifier.weight(1f), grid, PaddingValues(start = 20.dp, end = 20.dp, bottom = 16.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            if (low) offer.mix(this)
            tiles(offer.shown, offer.tuning) { shelf, style -> if (offer.toggle(style)) hold.tile(shelf.key(style)) }
        }
        if (!low && !offer.tuning.empty && !WindowInsets.isImeVisible) Column(Modifier.background(Ink.raised.copy(alpha = 0.5f)).padding(horizontal = 20.dp, vertical = 6.dp)) {
            MixHeading(offer.tuning, offer::clear)
            for (i in offer.tuning.mix.indices) MixRow(offer.playback, offer.tuning, i)
        }
    }
}

/** A phone held upright: everything on one page, the buttons at the bottom. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun BoxScope.Page(
    offer: Offer, lead: Color, top: @Composable () -> Unit, ring: @Composable (() -> Unit) -> Unit, song: @Composable () -> Unit, bar: @Composable (Boolean) -> Unit,
) {
    val grid = rememberLazyGridState()
    val scope = rememberCoroutineScope()
    val focus = LocalFocusManager.current
    val density = LocalDensity.current
    val typing = WindowInsets.isImeVisible
    val clock = WindowInsets.safeDrawing.only(WindowInsetsSides.Top)
    val find = 3 + offer.rows
    val hold = rememberHold(grid, offer.rows)
    fun jump(shelf: Shelf) {
        focus.clearFocus()
        offer.query.clearText()
        val covered = grid.layoutInfo.visibleItemsInfo.find { it.key == "find" }?.size?.height ?: 0
        scope.launch { grid.animateScrollToItem(find + 1 + offer.start(shelf), -covered) }
    }
    // The first results show right below the field.
    val place by rememberUpdatedState(find)
    LaunchedEffect(offer.query) { snapshotFlow { offer.query.text.toString() }.drop(1).collect { if (it.isNotEmpty()) grid.requestScrollToItem(place) } }
    Backdrop(lead) {
        val at = grid.layoutInfo.visibleItemsInfo.find { it.key == "ring" }
        if (at == null) Offset.Zero to 0f
        else Offset(size.width / 2, clock.getTop(this) + at.offset.y + at.size.height / 2f) to (1 + at.offset.y / at.size.height.toFloat()).coerceIn(0f, 1f)
    }
    LazyVerticalGrid(
        GridCells.Adaptive(80.dp),
        Modifier.align(Alignment.TopCenter).widthIn(max = 640.dp).windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Top + WindowInsetsSides.Horizontal)).imePadding(),
        grid, PaddingValues(start = 16.dp, end = 16.dp, bottom = if (typing) 16.dp else 160.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        whole("head") { top() }
        whole("ring") { ring { scope.launch { grid.animateScrollToItem(3) } } }
        whole("song") { song() }
        offer.mix(this)
        stickyHeader("find") {
            val here by remember { derivedStateOf { grid.shelf() } }
            // It hides the tiles that pass below it, but not the glow of the page.
            val stuck by remember(find) { derivedStateOf { grid.firstVisibleItemIndex >= find } }
            Find(
                offer.query, offer.count, offer.all, here, ::jump,
                Modifier.bleed(16.dp).then(if (stuck) Modifier.background(COVER) else Modifier).padding(horizontal = 16.dp, vertical = 9.dp),
            )
        }
        tiles(offer.shown, offer.tuning) { shelf, style -> if (offer.toggle(style)) hold.tile(shelf.key(style)) }
    }
    // Whatever leaves the page fades away below the clock.
    Canvas(Modifier.matchParentSize().clearAndSetSemantics { }) {
        val top = clock.getTop(this).toFloat()
        val end = top + 24.dp.toPx()
        val shown = if (grid.firstVisibleItemIndex > 0) 1f else (grid.firstVisibleItemScrollOffset / 24.dp.toPx()).coerceAtMost(1f)
        drawRect(Brush.verticalGradient(top / end to Ink.night, 1f to Color.Transparent, endY = end), size = Size(size.width, end), alpha = shown)
    }
    val away by remember { derivedStateOf { grid.firstVisibleItemIndex > 2 || grid.firstVisibleItemIndex == 2 && grid.firstVisibleItemScrollOffset > with(density) { 24.dp.toPx() } } }
    if (!typing) Column(
        Modifier.align(Alignment.BottomCenter).fillMaxWidth().background(Ink.bar).drawBehind { drawLine(Ink.line, Offset.Zero, Offset(size.width, 0f), 1.dp.toPx()) }
            .windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom + WindowInsetsSides.Horizontal)).padding(horizontal = 20.dp, vertical = 10.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) { bar(away) }
}

private val COVER = Brush.verticalGradient(0f to Ink.night, 0.92f to Ink.night, 1f to Color.Transparent)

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
        Box(Modifier.size(34.dp).clip(RoundedCornerShape(10.dp)), contentAlignment = Alignment.Center) {
            for (layer in listOf(R.drawable.ic_launcher_background, R.drawable.ic_launcher_foreground)) Image(painterResource(layer), null, Modifier.requiredSize(51.dp))
        }
        BasicText(
            stringResource(R.string.app_name), Modifier.weight(1f).padding(start = 10.dp).semantics { heading() },
            style = TextStyle(color = Ink.paper, fontFamily = Loud, fontWeight = FontWeight.SemiBold),
            autoSize = TextAutoSize.StepBased(minFontSize = 10.sp, maxFontSize = 15.sp, stepSize = 0.5.sp), maxLines = 1,
        )
        RoundButton(Icons.Library, stringResource(R.string.library), { open(Sheet.Library) }, size = 46.dp)
        RoundButton(Icons.Moon, stringResource(R.string.timer), { open(Sheet.Timer) }, size = 46.dp,
            tint = if (timer != null) MaterialTheme.colorScheme.primary else Ink.paper, badge = timer != null)
        RoundButton(Icons.Info, stringResource(R.string.more), { open(Sheet.About) }, size = 46.dp)
    }
}

/** The ribbon, with the lit genres inside. */
@Composable
private fun Ring(lit: List<Pair<Style, Float>>, pulse: Pulse, size: Dp, onClick: (() -> Unit)? = null) {
    val ribbon = remember { Ribbon() }
    val colors = remember(lit) { lit.map { it.first.color to it.second } }
    val label = stringResource(R.string.pick)
    Box(Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) {
        Box(
            Modifier.size(size).clip(CircleShape).clickable(
                remember { MutableInteractionSource() }, null, enabled = onClick != null, onClickLabel = label, role = Role.Button,
            ) { onClick?.invoke() },
            contentAlignment = Alignment.Center,
        ) {
            Canvas(Modifier.matchParentSize().graphicsLayer().clearAndSetSemantics { }) {
                pulse.frame
                ribbon.colors(colors)
                ribbon.shape(pulse.phase, pulse.bass, pulse.mid, pulse.high, this.size.width)
                drawIntoCanvas { ribbon.draw(it.nativeCanvas, center.x, center.y, this.size.width) }
            }
            Names(lit.map { it.first }, size)
        }
    }
}

@Composable
private fun Names(styles: List<Style>, ring: Dp) {
    val count = styles.size
    // Sizes follow the ring, not the system font size. Otherwise the names would run into the ribbon.
    fun share(of: Float) = ring * of
    val letters = with(LocalDensity.current) { share(when (count) { 1 -> 0.07f; 0, 2, 3 -> 0.054f; else -> 0.043f }).toSp() }
    Column(Modifier.width(share(0.6f)), Arrangement.spacedBy(share(if (count > 3) 0.018f else 0.026f)), Alignment.CenterHorizontally) {
        if (count > 0) Row(horizontalArrangement = Arrangement.spacedBy(share(if (count == 5) 0.016f else 0.024f))) {
            val one = share(when (count) { 1 -> 0.28f; 2 -> 0.19f; 3 -> 0.13f; 4 -> 0.094f; else -> 0.076f })
            for (style in styles) Sign(style.id, style.color, Modifier.size(one), lit = true)
        }
        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            @Composable
            fun label(text: String, color: Color) = BasicText(
                text,
                style = TextStyle(color = color, fontFamily = Loud, fontWeight = FontWeight.SemiBold, textAlign = TextAlign.Center, lineBreak = LineBreak.Heading, letterSpacing = (-0.03f).em(letters)),
                autoSize = TextAutoSize.StepBased(minFontSize = letters * 0.62f, maxFontSize = letters, stepSize = letters * 0.04f), maxLines = if (count == 1) 2 else 1,
            )
            if (count == 0) label(stringResource(R.string.pick), Color(0xFFD4D5E2))
            for (style in styles) label(stringResource(style.title), lerp(style.color, Color.White, 0.38f))
        }
    }
}

private fun Float.em(size: androidx.compose.ui.unit.TextUnit) = size * this

/** Title, what is going on and the time line. */
@Composable
private fun Song(playback: Playback, piece: Piece?, phase: Phase, empty: Boolean, pulse: Pulse, color: Color, openMap: () -> Unit) {
    val res = LocalResources.current
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        val title = if (empty) stringResource(R.string.silence) else piece?.let { Words.title(res, it) } ?: stringResource(R.string.now_ready)
        Text(title, Modifier.semantics { liveRegion = LiveRegionMode.Polite }, style = MaterialTheme.typography.titleLarge, textAlign = TextAlign.Center, maxLines = 1, overflow = TextOverflow.Ellipsis)
        val facts = pulse.facts
        val line = when {
            empty -> stringResource(R.string.silence_hint)
            phase == Phase.Interrupted -> stringResource(R.string.now_interrupted)
            phase.wanted && pulse.waiting -> stringResource(R.string.now_loading)
            piece == null -> if (phase.wanted) "" else stringResource(R.string.tap_play)
            facts == null -> ""
            else -> {
                val chord = ChordCue.label(facts.chord, res.getBoolean(R.bool.english_titles))
                listOf(stringResource(Words.section(facts.section)), "${facts.bpm} BPM", chord).filter { it.isNotEmpty() }.joinToString(" · ")
            }
        }
        Text(line, Modifier.padding(top = 3.dp), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium, textAlign = TextAlign.Center, maxLines = 1, overflow = TextOverflow.Ellipsis)
        Timeline(playback, piece, pulse, color, openMap)
    }
}

/** Scrub locally, and ask the composer to seek only when the touch ends. */
@Composable
private fun Timeline(playback: Playback, piece: Piece?, pulse: Pulse, color: Color, openMap: () -> Unit) {
    val number by playback.number.collectAsStateWithLifecycle()
    var map by remember(piece?.seed) { mutableStateOf<SongMap?>(null) }
    LaunchedEffect(piece) { map = piece?.let { playback.map(it) } }
    // Hold the requested position until the jump reaches the speaker.
    var preview by remember(piece?.seed, number) { mutableStateOf<Float?>(null) }
    val score = map
    val length = score?.durationMs ?: 0L
    val value = when {
        piece == null -> 0f
        preview != null -> preview!!
        score != null -> (score.time(pulse.bar) + pulse.inBar * (score.time(pulse.bar + 1) - score.time(pulse.bar))) / length
        else -> (pulse.bar + pulse.inBar) / pulse.bars.coerceAtLeast(1)
    }.coerceIn(0f, 1f)
    fun clock(share: Float) = if (score == null) "–:––" else Words.duration((share * length).toLong())
    Column(Modifier.padding(top = 4.dp), Arrangement.spacedBy((-14).dp)) {
        Track(value, stringResource(R.string.seek), "${clock(value)} / ${clock(1f)}", color, { preview = it }, {
            val target = preview
            if (score != null && target != null && piece != null) playback.replay(piece, score.barAt((target * length).toLong())) else preview = null
        }, enabled = piece != null)
        Row(Modifier.fillMaxWidth(), Arrangement.SpaceBetween, Alignment.CenterVertically) {
            val style = MaterialTheme.typography.bodySmall
            Text(clock(value), Modifier.width(52.dp).clearAndSetSemantics { }, color = Ink.quiet, style = style)
            RoundButton(Icons.Map, stringResource(R.string.open_map), openMap, size = 44.dp, tint = Ink.quiet, enabled = piece != null, picture = 19.dp)
            Text(clock(1f), Modifier.width(52.dp).clearAndSetSemantics { }, color = Ink.quiet, style = style, textAlign = TextAlign.End)
        }
    }
}

/** What plays, once its title has scrolled away. */
@Composable
private fun Hearing(shown: Boolean, title: String, styles: List<Style>) = AnimatedVisibility(shown) {
    Row(Modifier.height(28.dp).padding(bottom = 6.dp).clearAndSetSemantics { }, Arrangement.spacedBy(6.dp), Alignment.CenterVertically) {
        for (style in styles) Sign(style.id, style.color, Modifier.size(19.dp), lit = true)
        Text(title, Modifier.padding(start = 3.dp), style = MaterialTheme.typography.labelMedium, maxLines = 1, overflow = TextOverflow.Ellipsis)
    }
}

/** Dice, previous, play, next, heart: the same order and shape as on the web. */
@Composable
private fun Transport(playback: Playback, phase: Phase, piece: Piece?, empty: Boolean, die: Die, middle: Dp, onRoll: () -> Unit) {
    val favourites by playback.library.favourites.collectAsStateWithLifecycle()
    val liked = piece?.let { song -> favourites.any { it.sameVersion(song) } } == true
    val lead = MaterialTheme.colorScheme.primary
    Row(Modifier.fillMaxWidth(), Arrangement.SpaceBetween, Alignment.CenterVertically) {
        val dice = stringResource(R.string.inspire)
        Box(Modifier.size(56.dp).clip(CircleShape).clickable(role = Role.Button, onClickLabel = dice, onClick = onRoll).semantics { contentDescription = dice }, contentAlignment = Alignment.Center) {
            // The die is bigger than the place it takes, so that it can jump.
            die.Picture(Modifier.requiredSize(80.dp))
        }
        RoundButton(Icons.Previous, stringResource(R.string.previous_piece), { playback.previous() }, picture = 27.dp)
        val label = stringResource(if (phase.wanted) R.string.pause else R.string.play)
        Box(
            Modifier.size(middle).drawBehind { drawCircle(Brush.radialGradient(0.45f to lead.copy(alpha = 0.42f), 1f to Color.Transparent, radius = size.width), size.width) }
                .clip(CircleShape).background(Ink.paper).clickable(role = Role.Button, onClickLabel = label) { if (empty) onRoll() else playback.toggle() }.semantics { contentDescription = label },
            contentAlignment = Alignment.Center,
        ) { Icon(if (phase.wanted) Icons.Pause else Icons.Play, null, Modifier.size(34.dp), tint = Color(0xFF101018)) }
        RoundButton(Icons.Next, stringResource(R.string.next_piece), { playback.next() }, picture = 27.dp, enabled = !empty)
        RoundButton(
            if (liked) Icons.HeartFull else Icons.Heart, stringResource(if (liked) R.string.favourite_remove else R.string.favourite_add),
            { playback.favourite() }, size = 56.dp, picture = 27.dp, enabled = piece != null, tint = if (liked) Ink.love else Ink.paper,
        )
    }
}

@Composable
private fun Note(text: String) = Box(Modifier.fillMaxWidth().padding(horizontal = 16.dp), contentAlignment = Alignment.Center) {
    Text(
        text, Modifier.clip(RoundedCornerShape(16.dp)).background(Ink.paper).padding(horizontal = 16.dp, vertical = 9.dp),
        color = Ink.night, style = MaterialTheme.typography.labelLarge, textAlign = TextAlign.Center,
    )
}
