package cz.garon.musicgenerator.ui

import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.togetherWith
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.TextAutoSize
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.SnackbarDuration
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.SnackbarResult
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Text
import androidx.compose.material3.rememberSliderState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.SideEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Shadow
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.layout.positionInRoot
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.lerp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Inspiration
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning
import kotlinx.coroutines.launch
import kotlin.math.pow

private enum class Sheet { Styles, Library, Timer, About, Map }

@Composable
fun PlayerScreen(playback: Playback, still: Boolean) {
    val tuning by playback.library.tuning.collectAsStateWithLifecycle()
    val phase by playback.phase.collectAsStateWithLifecycle()
    val catalog = playback.catalog
    val colors = remember(tuning.mix) { tuning.mix.map { catalog.color(it.style) to it.weight } }
    val accent = colors.maxBy { it.second }.first
    var sheet by rememberSaveable { mutableStateOf<Sheet?>(null) }
    val pulse = rememberPulse(playback, phase == Phase.Playing, still, covered = sheet != null)
    var center by remember { mutableStateOf(Offset.Zero) }
    var radius by remember { mutableFloatStateOf(0f) }
    val snack = remember { SnackbarHostState() }
    val scope = rememberCoroutineScope()
    val res = LocalResources.current

    fun inspire() {
        val before = tuning
        val new = Inspiration.next(catalog.styles.map { it.id }, before)
        playback.selectGenres(new)
        if (!phase.wanted) playback.play()
        scope.launch {
            snack.currentSnackbarData?.dismiss()
            val result = snack.showSnackbar(
                res.getString(R.string.inspired, Words.mix(res, catalog, new, percents = false)),
                res.getString(R.string.undo), duration = SnackbarDuration.Short,
            )
            if (result == SnackbarResult.ActionPerformed && playback.library.tuning.value == new) {
                playback.selectGenres(before)
            }
        }
    }

    MusicTheme(accent) {
        BoxWithConstraints(Modifier.fillMaxSize().background(Ink.night)) {
            val wide = maxWidth > maxHeight * 1.15f && maxWidth > 560.dp
            val low = !wide && maxHeight < 620.dp
            Aura(pulse, { role -> if (phase == Phase.Playing && pulse.alive) catalog.styles.getOrNull(pulse.now.source(role))?.color else null }, colors, center, radius, Modifier.fillMaxSize())
            val hero: @Composable (Modifier) -> Unit = { m ->
                Hero(tuning, playback, pulse, phase, onStyles = { sheet = Sheet.Styles }, onPlace = { c, r ->
                    center = c
                    radius = r
                }, modifier = m)
            }
            val panel: @Composable () -> Unit = {
                Mixer(playback, tuning) { sheet = Sheet.Styles }
                Spacer(Modifier.height(if (wide) 18.dp else 26.dp))
                NowPlaying(playback, pulse, phase) { sheet = Sheet.Map }
                Transport(playback, phase, ::inspire)
            }
            if (wide) {
                Row(Modifier.fillMaxSize().safeDrawingPadding().padding(horizontal = 20.dp), verticalAlignment = Alignment.CenterVertically) {
                    Column(Modifier.weight(1f).fillMaxHeight()) {
                        TopBar(playback) { sheet = it }
                        hero(Modifier.weight(1f).fillMaxWidth())
                    }
                    Spacer(Modifier.width(28.dp))
                    Column(Modifier.weight(1f).widthIn(max = 520.dp).verticalScroll(rememberScrollState()).padding(vertical = 12.dp)) { panel() }
                }
            } else {
                Column(
                    Modifier.align(Alignment.TopCenter).widthIn(max = 600.dp).fillMaxSize().safeDrawingPadding().then(if (low) Modifier.verticalScroll(rememberScrollState()) else Modifier).padding(horizontal = 20.dp),
                ) {
                    TopBar(playback) { sheet = it }
                    hero(if (low) Modifier.fillMaxWidth().height(250.dp) else Modifier.weight(1f).fillMaxWidth())
                    panel()
                    Spacer(Modifier.height(16.dp))
                }
            }
            SnackbarHost(snack, Modifier.align(Alignment.TopCenter).safeDrawingPadding().padding(top = 56.dp).widthIn(max = 480.dp))
        }
        when (sheet) {
            Sheet.Styles -> StylesSheet(playback, tuning) { sheet = null }
            Sheet.Map -> {
                // Keep the selected score open even if the player reaches the next song.
                val target = remember { playback.piece.value }
                if (target != null) SongMapSheet(playback, target, { sheet = null }, { bar ->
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

@Composable
private fun TopBar(playback: Playback, open: (Sheet) -> Unit) {
    val timer by playback.timer.collectAsStateWithLifecycle()
    Row(Modifier.fillMaxWidth().padding(top = 6.dp), verticalAlignment = Alignment.CenterVertically) {
        val title = stringResource(R.string.app_name)
        BasicText(
            title, Modifier.weight(1f).semantics { heading() },
            style = TextStyle(color = Ink.paper, fontFamily = Loud, fontWeight = FontWeight.Medium, lineHeight = 18.sp),
            autoSize = TextAutoSize.StepBased(minFontSize = 11.sp, maxFontSize = 15.sp, stepSize = 0.5.sp),
            maxLines = 2,
        )
        RoundButton(Icons.Library, stringResource(R.string.library), { open(Sheet.Library) }, size = 48.dp, fill = Ink.raised)
        RoundButton(Icons.Moon, stringResource(R.string.timer), { open(Sheet.Timer) }, size = 48.dp,
            tint = if (timer != null) MaterialTheme.colorScheme.primary else Ink.paper, badge = timer != null)
        RoundButton(Icons.Info, stringResource(R.string.more), { open(Sheet.About) }, size = 48.dp)
    }
}

/** The names of the styles, each as big as its share, inside the wreath. */
@Composable
private fun Hero(tuning: Tuning, playback: Playback, pulse: Pulse, phase: Phase, onStyles: () -> Unit, onPlace: (Offset, Float) -> Unit, modifier: Modifier) {
    val catalog = playback.catalog
    val label = stringResource(R.string.styles_change)
    BoxWithConstraints(
        modifier.onGloballyPositioned {
            val p = it.positionInRoot()
            onPlace(Offset(p.x + it.size.width / 2f, p.y + it.size.height / 2f), minOf(it.size.width * 0.40f, it.size.height * 0.37f))
        },
        contentAlignment = Alignment.Center,
    ) {
        val r: Dp = minOf(maxWidth * 0.40f, maxHeight * 0.37f)
        Column(
            Modifier.width(r * 1.56f).clickable(remember { MutableInteractionSource() }, null, onClickLabel = label, role = Role.Button, onClick = onStyles).padding(vertical = 6.dp),
            horizontalAlignment = Alignment.CenterHorizontally,
        ) {
            val many = tuning.mix.size
            val most = (r * 1.25f).coerceAtMost(260.dp) / many
            tuning.mix.forEach { s ->
                val style = catalog.style(s.style) ?: return@forEach
                val share by animateFloatAsState(s.weight, label = "share")
                val color = style.color
                val biggest = lerp(15.sp, 46.sp, share.coerceIn(0f, 1f).pow(0.7f))
                Box(Modifier.heightIn(max = most).fillMaxWidth(), contentAlignment = Alignment.Center) {
                    BasicText(
                        stringResource(style.title),
                        style = TextStyle(color = androidx.compose.ui.graphics.lerp(color, Color.White, 0.22f), fontFamily = Loud, fontWeight = FontWeight.SemiBold, textAlign = TextAlign.Center, shadow = Shadow(Ink.night.copy(alpha = 0.85f), blurRadius = 18f)),
                        maxLines = 1, softWrap = false,
                        autoSize = TextAutoSize.StepBased(minFontSize = 11.sp, maxFontSize = biggest, stepSize = 0.5.sp),
                    )
                }
            }
            val note = when {
                phase == Phase.Loading -> R.string.now_loading
                phase == Phase.Interrupted -> R.string.now_interrupted
                phase == Phase.Playing && pulse.changing -> R.string.now_changing
                else -> 0
            }
            Box(Modifier.padding(top = 8.dp).height(20.dp), contentAlignment = Alignment.Center) {
                AnimatedContent(note, transitionSpec = { fadeIn() togetherWith fadeOut() }, label = "note") {
                    if (it != 0) Text(stringResource(it), color = Ink.paper, style = MaterialTheme.typography.bodySmall, textAlign = TextAlign.Center, maxLines = 1)
                    else Row(verticalAlignment = Alignment.CenterVertically) {
                        BasicText(
                            label,
                            Modifier.weight(1f, fill = false),
                            style = MaterialTheme.typography.bodySmall.copy(color = Ink.quiet),
                            autoSize = TextAutoSize.StepBased(minFontSize = 10.sp, maxFontSize = 12.sp, stepSize = 0.5.sp),
                            maxLines = 1, overflow = TextOverflow.Ellipsis,
                        )
                        Icon(Icons.Down, null, Modifier.padding(start = 4.dp).size(14.dp), tint = Ink.quiet)
                    }
                }
            }
        }
    }
}

@Composable
private fun NowPlaying(playback: Playback, pulse: Pulse, phase: Phase, openMap: () -> Unit) {
    val piece by playback.piece.collectAsStateWithLifecycle()
    val res = LocalResources.current
    val facts = pulse.facts
    Column {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f).clickable(enabled = piece != null, role = Role.Button, onClickLabel = stringResource(R.string.open_map), onClick = openMap)) {
                AnimatedContent(piece, contentKey = { it?.seed }, transitionSpec = { fadeIn() togetherWith fadeOut() }, label = "title") { p ->
                    Text(p?.let { Words.title(res, it) } ?: stringResource(R.string.now_ready), color = Ink.paper, style = MaterialTheme.typography.titleLarge, maxLines = 1, overflow = TextOverflow.Ellipsis)
                }
                val line = if (piece == null) stringResource(R.string.tap_play) else buildList {
                    if (facts.section != ' ') add(stringResource(Words.section(facts.section)))
                    add(Words.key(res, facts.key, facts.mode))
                    Words.instruments(res, playback.catalog, pulse.now).takeIf { it.isNotEmpty() && phase == Phase.Playing }?.let { add(it) }
                }.joinToString(" · ")
                Text(line, Modifier.padding(top = 3.dp), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium, maxLines = 1, overflow = TextOverflow.Ellipsis)
            }
            AnimatedVisibility(piece != null) {
                RoundButton(Icons.Map, stringResource(R.string.open_map), openMap, size = 48.dp)
            }
        }
        val song = piece
        if (song == null) Spacer(Modifier.height(36.dp)) else Playhead(playback, pulse, song)
    }
}

/** Scrub locally, and ask the composer to seek only when the touch ends. */
@Composable
private fun Playhead(playback: Playback, pulse: Pulse, piece: Piece) {
    val number by playback.number.collectAsStateWithLifecycle()
    // Hold the requested position until the jump reaches the speaker.
    var preview by remember(piece.seed, number) { mutableStateOf<Float?>(null) }
    val slider = rememberSliderState()
    // The thumb moves only a few pixels per second. A spring would request a frame at every vsync.
    val position = preview ?: pulse.progress
    SideEffect { slider.value = position }
    val label = stringResource(R.string.seek)
    Slider(
        state = slider,
        onValueChange = { preview = it },
        onValueChangeFinished = {
            val value = preview
            val bars = pulse.now.pieceBars
            if (value != null && bars > 0 && playback.piece.value?.seed == piece.seed) {
                playback.replay(piece, (value * bars).toInt().coerceIn(0, bars - 1))
            } else preview = null
        },
        modifier = Modifier.fillMaxWidth().semantics { contentDescription = label },
        colors = SliderDefaults.colors(inactiveTrackColor = Ink.raised, thumbColor = Ink.paper),
    )
}

@Composable
private fun Mixer(playback: Playback, tuning: Tuning, onAdd: () -> Unit) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        if (tuning.mix.size == 1) {
            Action(stringResource(R.string.styles_add), onAdd, Modifier.fillMaxWidth(), Icons.Plus)
            return@Row
        }
        MixBar(tuning, playback.catalog::color, { id -> playback.catalog.style(id)?.let { stringResource(it.title) } ?: id }, playback::tune, Modifier.weight(1f))
        RoundButton(Icons.Plus, stringResource(R.string.styles_add), onAdd, fill = Ink.raised)
    }
}

@Composable
private fun Transport(playback: Playback, phase: Phase, onInspire: () -> Unit) {
    val piece by playback.piece.collectAsStateWithLifecycle()
    val favourites by playback.library.favourites.collectAsStateWithLifecycle()
    val liked = piece?.let { song -> favourites.any { it.sameVersion(song) } } == true
    BoxWithConstraints {
        val tight = maxWidth < 310.dp          // a small phone lying on its side
        val side = if (tight) 48.dp else 52.dp
        val middle = if (tight) 66.dp else 80.dp
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
            RoundButton(Icons.Dice, stringResource(R.string.inspire), onInspire, size = side, fill = Ink.raised)
            RoundButton(Icons.Previous, stringResource(R.string.previous_piece), { playback.previous() }, size = side)
            val wanted = phase.wanted
            val label = stringResource(if (wanted) R.string.pause else R.string.play)
            val press by animateFloatAsState(if (wanted) 1f else 0.94f, label = "play")
            Box(
                Modifier.graphicsLayer {
                    scaleX = press
                    scaleY = press
                }.size(middle).clip(CircleShape).background(Ink.paper).clickable(role = Role.Button, onClickLabel = label) { playback.toggle() }.semantics { contentDescription = label },
                contentAlignment = Alignment.Center,
            ) {
                if (phase == Phase.Loading) CircularProgressIndicator(Modifier.size(middle).padding(3.dp), color = Ink.night, strokeWidth = 3.dp)
                Icon(if (wanted) Icons.Pause else Icons.Play, null, Modifier.size(36.dp), tint = Ink.night)
            }
            RoundButton(Icons.Next, stringResource(R.string.next_piece), { playback.next() }, size = side)
            if (piece == null) {
                Box(Modifier.size(side).background(Ink.raised, CircleShape), contentAlignment = Alignment.Center) {
                    Icon(Icons.Heart, null, Modifier.size(side * 0.48f), tint = Ink.faint)
                }
            } else {
                RoundButton(if (liked) Icons.HeartFull else Icons.Heart,
                    stringResource(if (liked) R.string.favourite_remove else R.string.favourite_add),
                    { playback.favourite() }, size = side, fill = Ink.raised,
                    tint = if (liked) MaterialTheme.colorScheme.primary else Ink.paper)
            }
        }
    }
}
