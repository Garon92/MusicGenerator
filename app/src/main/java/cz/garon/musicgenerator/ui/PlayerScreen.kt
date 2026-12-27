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
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.TextAutoSize
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.SnackbarResult
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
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
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Shadow
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.layout.positionInRoot
import androidx.compose.ui.platform.LocalDensity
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
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Inspiration
import cz.garon.musicgenerator.model.Tuning
import kotlinx.coroutines.launch
import kotlin.math.pow
import kotlin.math.roundToInt

enum class Sheet { Styles, Tune, Band, Library, Timer, About, Map, Radio }

@Composable
fun PlayerScreen(playback: Playback, still: Boolean) {
    val tuning by playback.library.tuning.collectAsState()
    val phase by playback.phase.collectAsState()
    val catalog = playback.catalog
    val colors = remember(tuning.mix) { tuning.mix.map { catalog.color(it.style) to it.weight } }
    val accent = colors.maxBy { it.second }.first
    var sheet by rememberSaveable { mutableStateOf<Sheet?>(null) }
    val pulse = rememberPulse(playback, phase == Phase.Playing, still, sheet == Sheet.Band)
    var center by remember { mutableStateOf(Offset.Zero) }
    var radius by remember { mutableFloatStateOf(0f) }
    val snack = remember { SnackbarHostState() }
    val scope = rememberCoroutineScope()
    val res = LocalResources.current

    fun inspire() {
        val before = tuning
        val new = Inspiration.next(catalog.styles.map { it.id }, before)
        playback.tune(new)
        if (!phase.wanted) playback.play()
        scope.launch {
            snack.currentSnackbarData?.dismiss()
            val mood = if (new.mood >= 0) " · " + res.getString(MOODS[new.mood]).lowercase() else ""
            if (snack.showSnackbar(res.getString(R.string.inspired, Words.mix(res, catalog, new, percents = false) + mood), res.getString(R.string.undo), withDismissAction = false) == SnackbarResult.ActionPerformed) {
                if (playback.library.tuning.value == new) playback.tune(before)
            }
        }
    }

    MusicTheme(accent) {
        BoxWithConstraints(Modifier.fillMaxSize().background(Ink.night)) {
            val wide = maxWidth > maxHeight * 1.15f && maxWidth > 560.dp
            val low = !wide && maxHeight < 620.dp
            Aura(pulse, tuning, { role -> if (pulse.alive) catalog.styles.getOrNull(pulse.now.source(role))?.color else null }, colors, center, radius, Modifier.fillMaxSize())
            val hero: @Composable (Modifier) -> Unit = { m ->
                Hero(tuning, playback, pulse, phase, onStyles = { sheet = Sheet.Styles }, onRadio = { sheet = Sheet.Radio }, onMix = { sheet = Sheet.Band }, onPlace = { c, r ->
                    center = c
                    radius = r
                }, modifier = m)
            }
            val panel: @Composable () -> Unit = {
                NowPlaying(playback, pulse, phase) { sheet = Sheet.Map }
                Spacer(Modifier.height(14.dp))
                Mixer(playback, tuning) { sheet = Sheet.Styles }
                Spacer(Modifier.height(12.dp))
                Tempo(playback, tuning, pulse)
                Spacer(Modifier.height(14.dp))
                Transport(playback, phase, tuning.handmade > (if (tuning.bpm > 0) 1 else 0), onInspire = ::inspire, onTune = { sheet = Sheet.Tune })
            }
            if (wide) {
                Row(Modifier.fillMaxSize().safeDrawingPadding().padding(horizontal = 20.dp), verticalAlignment = Alignment.CenterVertically) {
                    Column(Modifier.weight(1f).fillMaxHeight()) {
                        TopBar(playback, tuning.band.isNotEmpty()) { sheet = it }
                        hero(Modifier.weight(1f).fillMaxWidth())
                    }
                    Spacer(Modifier.width(28.dp))
                    Column(Modifier.weight(1f).widthIn(max = 520.dp).verticalScroll(rememberScrollState()).padding(vertical = 12.dp)) { panel() }
                }
            } else {
                Column(
                    Modifier.align(Alignment.TopCenter).widthIn(max = 600.dp).fillMaxSize().safeDrawingPadding().then(if (low) Modifier.verticalScroll(rememberScrollState()) else Modifier).padding(horizontal = 20.dp),
                ) {
                    TopBar(playback, tuning.band.isNotEmpty()) { sheet = it }
                    hero(if (low) Modifier.fillMaxWidth().height(250.dp) else Modifier.weight(1f).fillMaxWidth())
                    panel()
                    Spacer(Modifier.height(16.dp))
                }
            }
            SnackbarHost(snack, Modifier.align(Alignment.TopCenter).safeDrawingPadding().padding(top = 56.dp).widthIn(max = 480.dp))
        }
        when (sheet) {
            Sheet.Styles -> StylesSheet(playback, tuning) { sheet = null }
            Sheet.Tune -> TuneSheet(playback, tuning, onBand = { sheet = Sheet.Band }) { sheet = null }
            Sheet.Band -> BandSheet(playback, tuning, pulse, phase) { sheet = null }
            Sheet.Radio -> RadioSheet(playback) { sheet = null }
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
private fun TopBar(playback: Playback, locked: Boolean, open: (Sheet) -> Unit) {
    val mix by playback.mix.collectAsState()
    val bandActive = locked || mix.changed
    val timer by playback.timer.collectAsState()
    val radio by playback.radio.collectAsState()
    val mode = radio?.mode
    val accent = MaterialTheme.colorScheme.primary
    BoxWithConstraints(Modifier.fillMaxWidth().padding(top = 4.dp)) {
        val side = minOf(48.dp, maxWidth / 5)
        val room = maxWidth - side * 5
        val scale = LocalDensity.current.fontScale
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.SpaceBetween) {
            if (room >= 28.dp * scale) {
                val title = stringResource(R.string.app_name)
                BasicText(
                    if (room < 78.dp * scale) "MG" else title,
                    Modifier.weight(1f).semantics { heading(); contentDescription = title },
                    style = TextStyle(color = Ink.paper, fontFamily = Loud, fontWeight = FontWeight.Medium, lineHeight = 16.sp),
                    autoSize = TextAutoSize.StepBased(minFontSize = 11.sp, maxFontSize = 13.sp, stepSize = 0.5.sp),
                    maxLines = 2,
                )
            }
            val label = if (mode == null) stringResource(R.string.radio) else stringResource(R.string.radio_active, stringResource(mode.title))
            RoundButton(Icons.Radio, label, { open(Sheet.Radio) }, size = side, tint = if (mode != null) accent else Ink.paper, badge = mode != null)
            RoundButton(Icons.Band, stringResource(R.string.band_edit), { open(Sheet.Band) }, size = side, tint = if (bandActive) accent else Ink.paper, badge = bandActive)
            RoundButton(Icons.Moon, stringResource(R.string.timer), { open(Sheet.Timer) }, size = side, tint = if (timer != null) accent else Ink.paper, badge = timer != null)
            RoundButton(Icons.Library, stringResource(R.string.library), { open(Sheet.Library) }, size = side)
            RoundButton(Icons.Info, stringResource(R.string.more), { open(Sheet.About) }, size = side)
        }
    }
}

/** The names of the styles, each as big as its share, inside the wreath. */
@Composable
private fun Hero(tuning: Tuning, playback: Playback, pulse: Pulse, phase: Phase, onStyles: () -> Unit, onRadio: () -> Unit, onMix: () -> Unit, onPlace: (Offset, Float) -> Unit, modifier: Modifier) {
    val catalog = playback.catalog
    val radio by playback.radio.collectAsState()
    val label = stringResource(R.string.styles_change)
    BoxWithConstraints(
        modifier.onGloballyPositioned {
            val p = it.positionInRoot()
            onPlace(Offset(p.x + it.size.width / 2f, p.y + it.size.height / 2f), minOf(it.size.width * 0.40f, it.size.height * 0.37f))
        },
        contentAlignment = Alignment.Center,
    ) {
        val r: Dp = minOf(maxWidth * 0.40f, maxHeight * 0.37f)
        val mix by playback.mix.collectAsState()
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
            val facts = pulse.facts
            val note = when {
                phase == Phase.Loading -> R.string.now_loading
                phase == Phase.Interrupted -> R.string.now_interrupted
                phase == Phase.Playing && (facts.busy || facts.morph < 0.99f) -> R.string.now_changing
                else -> 0
            }
            Box(Modifier.padding(top = 8.dp).height(20.dp), contentAlignment = Alignment.Center) {
                AnimatedContent(note, transitionSpec = { fadeIn() togetherWith fadeOut() }, label = "note") {
                    if (it != 0) Text(stringResource(it), color = Ink.paper, style = MaterialTheme.typography.bodySmall, textAlign = TextAlign.Center, maxLines = 1)
                    else Row(
                        modifier = if (radio != null) Modifier.clickable(role = Role.Button, onClickLabel = stringResource(R.string.radio), onClick = onRadio) else Modifier,
                        verticalAlignment = Alignment.CenterVertically,
                    ) {
                        val mode = radio?.mode
                        BasicText(
                            if (mode == null) label else stringResource(R.string.radio_active, stringResource(mode.title)),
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
        if (mix.changed) MixIndicator(mix, onMix, Modifier.align(Alignment.BottomCenter).padding(bottom = 6.dp))
    }
}

@Composable
private fun NowPlaying(playback: Playback, pulse: Pulse, phase: Phase, openMap: () -> Unit) {
    val mix by playback.mix.collectAsState()
    val piece by playback.piece.collectAsState()
    val favourites by playback.library.favourites.collectAsState()
    val res = LocalResources.current
    val facts = pulse.facts
    val liked = piece?.let { p -> favourites.any { it.sameVersion(p) } } == true
    val accent = MaterialTheme.colorScheme.primary
    Column {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f).clickable(enabled = piece != null, role = Role.Button, onClickLabel = stringResource(R.string.open_map), onClick = openMap)) {
                AnimatedContent(piece, contentKey = { it?.seed }, transitionSpec = { fadeIn() togetherWith fadeOut() }, label = "title") { p ->
                    Text(p?.let { Words.title(res, it) } ?: stringResource(R.string.now_ready), color = Ink.paper, style = MaterialTheme.typography.titleLarge, maxLines = 1, overflow = TextOverflow.Ellipsis)
                }
                val line = if (piece == null) stringResource(R.string.tap_play) else buildList {
                    if (facts.section != ' ') add(stringResource(Words.section(facts.section)))
                    add(Words.key(res, facts.key, facts.mode))
                    Words.instruments(res, playback.catalog, pulse.now, mix).takeIf { it.isNotEmpty() && phase == Phase.Playing }?.let { add(it) }
                }.joinToString(" · ")
                Text(line, Modifier.padding(top = 3.dp), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium, maxLines = 1, overflow = TextOverflow.Ellipsis)
            }
            AnimatedVisibility(piece != null) {
                Row {
                    RoundButton(Icons.Map, stringResource(R.string.open_map), openMap, size = 48.dp)
                    RoundButton(if (liked) Icons.HeartFull else Icons.Heart, stringResource(if (liked) R.string.favourite_remove else R.string.favourite_add), { playback.favourite() }, tint = if (liked) accent else Ink.paper)
                }
            }
        }
        val progress by animateFloatAsState(if (piece == null) 0f else pulse.progress, label = "progress")
        Box(
            Modifier.padding(top = 10.dp).fillMaxWidth().height(3.dp).drawBehind {
                val c = CornerRadius(size.height)
                drawRoundRect(Ink.line, cornerRadius = c)
                drawRoundRect(accent, size = Size(size.width * progress, size.height), cornerRadius = c)
            },
        )
    }
}

@Composable
private fun Mixer(playback: Playback, tuning: Tuning, onAdd: () -> Unit) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        MixBar(tuning, playback.catalog::color, { id -> playback.catalog.style(id)?.let { stringResource(it.title) } ?: id }, playback::tune, Modifier.weight(1f))
        RoundButton(Icons.Plus, stringResource(R.string.styles_add), onAdd, fill = Ink.raised)
    }
}

@Composable
private fun Tempo(playback: Playback, tuning: Tuning, pulse: Pulse) {
    val automatic = remember(tuning) { playback.automatic(tuning)[0] }
    val auto = tuning.bpm == 0
    val shown = if (!auto) tuning.bpm.toFloat() else if (pulse.bpm > 0) pulse.bpm else automatic
    fun step(by: Int) = playback.tune(tuning.copy(bpm = (shown.roundToInt() + by).coerceIn(Tuning.MIN_BPM, Tuning.MAX_BPM)))
    Row(verticalAlignment = Alignment.CenterVertically) {
        RoundButton(Icons.Minus, stringResource(R.string.tempo_slower), { step(-1) }, size = 48.dp)
        TempoRuler(shown, auto, { playback.tune(tuning.copy(bpm = it)) }, Modifier.weight(1f))
        RoundButton(Icons.Plus, stringResource(R.string.tempo_faster), { step(1) }, size = 48.dp)
        AutoChip(auto) { playback.tune(tuning.copy(bpm = if (auto) shown.roundToInt().coerceIn(Tuning.MIN_BPM, Tuning.MAX_BPM) else 0)) }
    }
}

@Composable
private fun Transport(playback: Playback, phase: Phase, tuned: Boolean, onInspire: () -> Unit, onTune: () -> Unit) {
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
            RoundButton(Icons.Tune, stringResource(R.string.tune), onTune, size = side, fill = Ink.raised, badge = tuned)
        }
    }
}
