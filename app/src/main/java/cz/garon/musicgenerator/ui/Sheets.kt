package cz.garon.musicgenerator.ui

import android.content.Intent
import android.net.Uri
import android.os.SystemClock
import androidx.activity.compose.BackHandler
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.animateContentSize
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.navigationBarsPadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.rememberModalBottomSheetState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.key
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.rotate
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.LiveRegionMode
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.liveRegion
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import cz.garon.musicgenerator.BuildConfig
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Export
import cz.garon.musicgenerator.engine.Family
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.SleepTimer
import cz.garon.musicgenerator.model.Dial
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.READY_MADE
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.update.Trouble
import cz.garon.musicgenerator.update.Update
import cz.garon.musicgenerator.update.Updater
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch

val MOODS = listOf(R.string.mood_0, R.string.mood_1, R.string.mood_2, R.string.mood_3, R.string.mood_4, R.string.mood_5, R.string.mood_6, R.string.mood_7)
private val RHYTHMS = listOf(R.string.rhythm_0, R.string.rhythm_1, R.string.rhythm_2, R.string.rhythm_3)
private val MODES = listOf(R.string.mode_0, R.string.mode_1, R.string.mode_2, R.string.mode_3, R.string.mode_4, R.string.mode_5, R.string.mode_6, R.string.mode_7, R.string.mode_8, R.string.mode_9, R.string.mode_10, R.string.mode_11)
private val MORPHS = listOf(2 to R.string.morph_2, 4 to R.string.morph_4, 8 to R.string.morph_8, 16 to R.string.morph_16, 32 to R.string.morph_32)
private val METRES = listOf(4 to "4/4", 3 to "3/4", 6 to "6/8", 7 to "7/8")

// The order is the one of familyNames() in the engine; drums and percussion are not offered.
private val INSTRUMENTS = listOf(
    R.string.family_i_piano, R.string.family_i_keys, R.string.family_i_organ, R.string.family_i_guitar, R.string.family_i_bass, R.string.family_i_strings, R.string.family_i_brass,
    R.string.family_i_sax, R.string.family_i_wind, R.string.family_i_mallet, R.string.family_i_folk, R.string.family_i_synth, R.string.family_i_voice,
)

private class DialText(val title: Int, val low: Int, val high: Int)

private val DIALS = mapOf(
    Dial.Energy to DialText(R.string.dial_Energy, R.string.dial_Energy_low, R.string.dial_Energy_high),
    Dial.Dance to DialText(R.string.dial_Dance, R.string.dial_Dance_low, R.string.dial_Dance_high),
    Dial.Acoustic to DialText(R.string.dial_Acoustic, R.string.dial_Acoustic_low, R.string.dial_Acoustic_high),
    Dial.Harmony to DialText(R.string.dial_Harmony, R.string.dial_Harmony_low, R.string.dial_Harmony_high),
    Dial.Melody to DialText(R.string.dial_Melody, R.string.dial_Melody_low, R.string.dial_Melody_high),
    Dial.Density to DialText(R.string.dial_Density, R.string.dial_Density_low, R.string.dial_Density_high),
    Dial.Brightness to DialText(R.string.dial_Brightness, R.string.dial_Brightness_low, R.string.dial_Brightness_high),
    Dial.Improvisation to DialText(R.string.dial_Improvisation, R.string.dial_Improvisation_low, R.string.dial_Improvisation_high),
    Dial.Variety to DialText(R.string.dial_Variety, R.string.dial_Variety_low, R.string.dial_Variety_high),
    Dial.Surprise to DialText(R.string.dial_Surprise, R.string.dial_Surprise_low, R.string.dial_Surprise_high),
    Dial.Reverb to DialText(R.string.dial_Reverb, R.string.dial_Reverb_low, R.string.dial_Reverb_high),
    Dial.Bass to DialText(R.string.dial_Bass, R.string.dial_Bass_low, R.string.dial_Bass_high),
    Dial.Swing to DialText(R.string.dial_Swing, R.string.dial_Swing_low, R.string.dial_Swing_high),
)

@OptIn(ExperimentalMaterial3Api::class)
@Composable
internal fun Panel(title: String, onClose: () -> Unit, trailing: @Composable () -> Unit = {}, whole: Boolean = false, back: (() -> Unit)? = null, content: @Composable ColumnScope.() -> Unit) {
    ModalBottomSheet(onClose, sheetState = rememberModalBottomSheetState(skipPartiallyExpanded = whole), containerColor = Ink.sheet, contentColor = Ink.paper, scrimColor = Ink.night.copy(alpha = 0.55f)) {
        BackHandler(enabled = back != null) { back?.invoke() }
        Row(Modifier.fillMaxWidth().padding(horizontal = 20.dp).heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
            if (back != null) RoundButton(Icons.Back, stringResource(R.string.back_to_band), back, size = 48.dp)
            Text(title, Modifier.weight(1f).semantics { heading() }, style = MaterialTheme.typography.titleLarge)
            trailing()
        }
        key(back != null) {
            Column(Modifier.fillMaxWidth().verticalScroll(rememberScrollState()).padding(horizontal = 20.dp).navigationBarsPadding().padding(bottom = 24.dp), content = content)
        }
    }
}

@Composable
internal fun Hint(text: String) = Text(text, Modifier.padding(top = 2.dp, bottom = 6.dp), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium)

@Composable
fun StylesSheet(playback: Playback, tuning: Tuning, onClose: () -> Unit) {
    val catalog = playback.catalog
    Panel(stringResource(R.string.styles), onClose) {
        val full = tuning.mix.size >= Tuning.MAX_STYLES
        Hint(stringResource(if (full) R.string.styles_full else R.string.styles_hint))
        val percents = tuning.percents()
        tuning.mix.forEachIndexed { i, s ->
            val style = catalog.style(s.style) ?: return@forEachIndexed
            val name = stringResource(style.title)
            Row(Modifier.fillMaxWidth().heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
                Text(name, Modifier.width(112.dp), color = style.color, style = MaterialTheme.typography.titleSmall, maxLines = 1, overflow = TextOverflow.Ellipsis)
                if (tuning.mix.size > 1) {
                    Track(s.weight, false, name, { playback.tune(playback.library.tuning.value.withShare(s.style, it)) }, Modifier.weight(1f), style.color)
                    Text("${percents[i]} %", Modifier.width(48.dp).padding(start = 8.dp), style = MaterialTheme.typography.labelMedium, color = Ink.quiet, maxLines = 1)
                    RoundButton(Icons.Close, stringResource(R.string.remove_style, name), { playback.tune(tuning.toggle(s.style)) }, size = 44.dp, tint = Ink.quiet)
                } else Spacer(Modifier.weight(1f))
            }
        }
        Family.entries.forEach { f ->
            SectionTitle(stringResource(f.title))
            FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                catalog.styles.filter { it.family == f }.forEach { s ->
                    val on = tuning.has(s.id)
                    Pill(stringResource(s.title), on, { playback.tune(tuning.toggle(s.id)) }, color = s.color, dot = s.color, enabled = on || !full)
                }
            }
        }
    }
}

@Composable
private fun Choice(title: String, options: List<String>, chosen: Int, onChange: (Int) -> Unit) {
    SectionTitle(title)
    FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Pill(stringResource(R.string.auto), chosen < 0, { onChange(-1) })
        options.forEachIndexed { i, o -> Pill(o, chosen == i, { onChange(if (chosen == i) -1 else i) }, color = MaterialTheme.colorScheme.primary) }
    }
}

@Composable
fun TuneSheet(playback: Playback, tuning: Tuning, onBand: () -> Unit, onClose: () -> Unit) {
    val auto = remember(tuning.mix, tuning.mood, tuning.rhythm, tuning.band) { playback.automatic(tuning) }
    var advanced by rememberSaveable { mutableStateOf(false) }

    @Composable
    fun dial(d: Dial) {
        val t = DIALS.getValue(d)
        DialRow(stringResource(t.title), stringResource(t.low), stringResource(t.high), tuning.dials[d], auto[1 + d.ordinal].coerceIn(0f, 1f), { playback.tune(playback.library.tuning.value.with(d, it)) }, Modifier.padding(top = 12.dp))
    }
    Panel(stringResource(R.string.tune), onClose, trailing = {
        if (tuning.handmade > 0) TextButton({ playback.tune(tuning.automatic()) }) { Text(stringResource(R.string.tune_reset), color = MaterialTheme.colorScheme.primary) }
    }) {
        Hint(stringResource(R.string.tune_hint))
        Action(stringResource(R.string.band_edit), onBand, Modifier.padding(top = 8.dp).fillMaxWidth(), Icons.Band)
        Choice(stringResource(R.string.mood), MOODS.map { stringResource(it) }, tuning.mood) { playback.tune(tuning.copy(mood = it)) }
        Spacer(Modifier.height(8.dp))
        listOf(Dial.Energy, Dial.Dance, Dial.Acoustic, Dial.Density, Dial.Melody).forEach { dial(it) }
        Choice(stringResource(R.string.rhythm), RHYTHMS.map { stringResource(it) }, tuning.rhythm) { playback.tune(tuning.copy(rhythm = it)) }
        Choice(stringResource(R.string.morph), MORPHS.map { stringResource(it.second) }, MORPHS.indexOfFirst { it.first == tuning.morph }) { playback.tune(tuning.copy(morph = MORPHS.getOrNull(it)?.first ?: 0)) }

        Row(
            Modifier.padding(top = 22.dp).fillMaxWidth().clip(RoundedCornerShape(18.dp)).background(Ink.raised).clickable(role = Role.Button) { advanced = !advanced }.padding(horizontal = 16.dp, vertical = 14.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Column(Modifier.weight(1f)) {
                Text(stringResource(R.string.advanced), style = MaterialTheme.typography.titleSmall)
                Text(stringResource(R.string.advanced_hint), style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
            }
            Icon(Icons.Down, null, Modifier.size(22.dp).rotate(if (advanced) 180f else 0f), tint = Ink.paper)
        }
        AnimatedVisibility(advanced) {
            Column {
                listOf(Dial.Harmony, Dial.Improvisation, Dial.Variety, Dial.Surprise, Dial.Brightness, Dial.Reverb, Dial.Bass, Dial.Swing).forEach { dial(it) }
                val res = LocalResources.current
                Choice(stringResource(R.string.key), res.getStringArray(R.array.keys_major).toList(), tuning.key) { playback.tune(tuning.copy(key = it)) }
                Choice(stringResource(R.string.mode), MODES.map { stringResource(it) }, tuning.mode) { playback.tune(tuning.copy(mode = it)) }
                Choice(stringResource(R.string.metre), METRES.map { it.second }, METRES.indexOfFirst { it.first == tuning.metre }) { playback.tune(tuning.copy(metre = METRES.getOrNull(it)?.first ?: Tuning.AUTO)) }
                Hint(stringResource(R.string.metre_next))
                SectionTitle(stringResource(R.string.instruments))
                Hint(stringResource(R.string.instruments_hint))
                FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Pill(stringResource(R.string.auto), tuning.families == 0, { playback.tune(tuning.copy(families = 0)) })
                    INSTRUMENTS.forEachIndexed { i, name ->
                        val bit = 1 shl i
                        Pill(stringResource(name), tuning.families and bit != 0, { playback.tune(tuning.copy(families = tuning.families xor bit)) }, color = MaterialTheme.colorScheme.primary)
                    }
                }
            }
        }
    }
}

@Composable
fun LibrarySheet(playback: Playback, tuning: Tuning, snack: SnackbarHostState, onClose: () -> Unit) {
    val res = LocalResources.current
    val context = LocalContext.current
    val presets by playback.library.presets.collectAsState()
    val favourites by playback.library.favourites.collectAsState()
    val history by playback.library.history.collectAsState()
    val playing by playback.piece.collectAsState()
    var tab by rememberSaveable { mutableIntStateOf(0) }
    var naming by rememberSaveable { mutableStateOf(false) }
    var saving by remember { mutableStateOf<Piece?>(null) }
    var working by remember { mutableStateOf<Pair<String, Int>?>(null) }
    val saver = rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("audio/mp4")) { uri: Uri? ->
        val p = saving ?: return@rememberLauncherForActivityResult
        saving = null
        if (uri == null) return@rememberLauncherForActivityResult
        val name = Words.title(res, p)
        playback.scope.launch {
            working = name to 0
            val ok = runCatching { Export.save(context.applicationContext, playback.catalog, p, uri) { working = name to (it * 100).toInt() } }.isSuccess
            working = null
            snack.showSnackbar(if (ok) res.getString(R.string.exported, name) else res.getString(R.string.export_failed))
        }
    }

    fun use(t: Tuning) {
        playback.tune(t)
        playback.play()
        onClose()
    }

    Panel(stringResource(R.string.library), onClose) {
        FlowRow(Modifier.padding(top = 4.dp, bottom = 6.dp), horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            listOf(R.string.tab_presets, R.string.tab_favourites, R.string.tab_history).forEachIndexed { i, t -> Pill(stringResource(t), tab == i, { tab = i }) }
        }
        working?.let { (name, percent) -> Hint(stringResource(R.string.exporting, name, percent)) }
        when (tab) {
            0 -> {
                Action(stringResource(R.string.preset_save), { naming = true }, Modifier.padding(top = 8.dp).fillMaxWidth(), Icons.Plus)
                if (presets.isNotEmpty()) {
                    SectionTitle(stringResource(R.string.mine))
                    presets.forEach { p -> Item(playback, p.name, p.tuning, tuning == p.tuning, { use(p.tuning) }, listOf(Triple(Icons.Trash, R.string.delete) { playback.library.delete(p) })) }
                    SectionTitle(stringResource(R.string.ready_made))
                } else Spacer(Modifier.height(10.dp))
                READY_MADE.forEach { p -> Item(playback, stringResource(p.title), p.tuning, tuning == p.tuning, { use(p.tuning) }) }
            }
            else -> {
                val list = if (tab == 1) favourites else history
                if (list.isEmpty()) Hint(stringResource(if (tab == 1) R.string.favourites_empty else R.string.history_empty))
                list.forEach { p ->
                    val liked = favourites.any { it.sameVersion(p) }
                    Item(playback, Words.title(res, p), p.tuning, playing?.sameVersion(p) == true, {
                        playback.replay(p)
                        onClose()
                    }, listOf(
                        Triple(Icons.Save, R.string.export) {
                            if (working == null) {
                                saving = p
                                saver.launch(Words.title(res, p) + ".m4a")
                            }
                        },
                        Triple(if (liked) Icons.HeartFull else Icons.Heart, if (liked) R.string.favourite_remove else R.string.favourite_add) { playback.library.toggleFavourite(p) },
                    ), piece = p)
                }
            }
        }
    }
    if (naming) {
        val name = playback.library.suggestPresetName(Words.mix(res, playback.catalog, tuning, percents = false))
        NameDialog(name, { candidate -> presets.any { it.name == candidate } }, { naming = false }) {
            playback.library.savePreset(it, tuning, System.currentTimeMillis())
            naming = false
        }
    }
}

@Composable
private fun Item(playback: Playback, title: String, t: Tuning, current: Boolean, onClick: () -> Unit, actions: List<Triple<ImageVector, Int, () -> Unit>> = emptyList(), piece: Piece? = null) {
    val res = LocalResources.current
    val colors = t.mix.map { playback.catalog.color(it.style) to it.weight }
    Row(
        Modifier.fillMaxWidth().heightIn(min = 60.dp).clip(RoundedCornerShape(14.dp)).background(if (current) Ink.raised else androidx.compose.ui.graphics.Color.Transparent).clickable(role = Role.Button, onClick = onClick).padding(horizontal = 8.dp, vertical = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Strip(colors, Modifier.size(width = 6.dp, height = 40.dp))
        Column(Modifier.weight(1f).padding(horizontal = 14.dp)) {
            Text(title, style = MaterialTheme.typography.titleSmall, maxLines = 1, overflow = TextOverflow.Ellipsis)
            fun description(x: Tuning): String = buildList {
                add(Words.mix(res, playback.catalog, x))
                if (x.bpm > 0) add("${x.bpm} BPM")
                if (x.mood >= 0) add(res.getString(MOODS[x.mood]).lowercase())
                for ((part, id) in x.band) {
                    val style = playback.catalog.style(id) ?: continue
                    add(res.getString(part.title) + " – " + res.getString(style.title))
                }
            }.joinToString(" · ")
            Text(description(t), style = MaterialTheme.typography.bodySmall, color = Ink.quiet, maxLines = if (t.band.isEmpty()) 1 else 4, overflow = TextOverflow.Ellipsis)
            if (piece != null && piece.changes.isNotEmpty()) {
                val destination = stringResource(R.string.change_from_bar, piece.changes.last().bar + 1, description(piece.finalTuning))
                Text(destination, style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.primary, maxLines = if (piece.finalTuning.band.isEmpty()) 2 else 4, overflow = TextOverflow.Ellipsis)
            }
        }
        actions.forEach { (icon, label, run) -> RoundButton(icon, stringResource(label), run, size = 44.dp, tint = Ink.quiet) }
    }
}

@Composable
private fun NameDialog(suggested: String, exists: (String) -> Boolean, onClose: () -> Unit, onSave: (String) -> Unit) {
    var name by rememberSaveable { mutableStateOf(suggested) }
    val candidate = name.trim().take(60)
    AlertDialog(
        onClose,
        confirmButton = {
            TextButton({ onSave(candidate) }, enabled = candidate.isNotBlank()) {
                Text(stringResource(if (exists(candidate)) R.string.preset_overwrite else R.string.save))
            }
        },
        dismissButton = { TextButton(onClose) { Text(stringResource(R.string.cancel), color = Ink.quiet) } },
        title = { Text(stringResource(R.string.preset_save), style = MaterialTheme.typography.titleMedium) },
        text = { OutlinedTextField(name, { name = it }, label = { Text(stringResource(R.string.preset_name)) }, singleLine = true) },
        containerColor = Ink.raised,
    )
}

@Composable
fun TimerSheet(playback: Playback, onClose: () -> Unit) {
    val timer by playback.timer.collectAsState()
    var now by remember { mutableLongStateOf(SystemClock.elapsedRealtime()) }
    LaunchedEffect(Unit) {
        while (true) {
            now = SystemClock.elapsedRealtime()
            delay(1000)
        }
    }
    Panel(stringResource(R.string.timer), onClose, whole = true) {
        Hint(
            when (val t = timer) {
                null -> stringResource(R.string.timer_hint)
                is SleepTimer.At -> stringResource(R.string.timer_left, Words.duration(t.time - now))
                SleepTimer.EndOfPiece -> stringResource(R.string.timer_left_end)
            },
        )
        FlowRow(Modifier.padding(top = 8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Pill(stringResource(R.string.timer_off), timer == null, { playback.sleep(null) })
            listOf(15, 30, 45, 60, 90, 120).forEach { m -> Pill(stringResource(R.string.timer_minutes, m), false, { playback.sleep(SleepTimer.At(SystemClock.elapsedRealtime() + m * 60_000L)) }) }
            Pill(stringResource(R.string.timer_end), timer == SleepTimer.EndOfPiece, { playback.sleep(SleepTimer.EndOfPiece) }, color = MaterialTheme.colorScheme.primary)
        }
    }
}

@Composable
fun AboutSheet(onClose: () -> Unit) {
    val context = LocalContext.current
    var licences by rememberSaveable { mutableStateOf(false) }
    fun open(url: String) = runCatching { context.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
    Panel(stringResource(if (licences) R.string.about_licences else R.string.more), { if (licences) licences = false else onClose() }, whole = true) {
        if (licences) {
            val text = remember { context.assets.open("licences.txt").bufferedReader().readText() }
            text.split("\n\n").forEach { Text(it, Modifier.padding(vertical = 6.dp), style = MaterialTheme.typography.bodyMedium, color = Ink.quiet) }
        } else {
            Hint(stringResource(R.string.about_text))
            Updates()
            Spacer(Modifier.height(8.dp))
            Line(Icons.Out, stringResource(R.string.about_more), "garon.cz") { open("https://garon.cz/") }
            Line(Icons.Out, stringResource(R.string.about_source), "GitHub") { open("https://github.com/Garon92/MusicGenerator") }
            Line(Icons.Info, stringResource(R.string.about_licences), "") { licences = true }
            Hint(stringResource(R.string.about_version, BuildConfig.VERSION_NAME + " (" + BuildConfig.VERSION_CODE + ")"))
        }
    }
}

/** A new version: the listener asks, downloads and confirms; nothing happens by itself. */
@Composable
private fun Updates() {
    val context = LocalContext.current
    val updater = remember { Updater.get(context) }
    val state by updater.state.collectAsState()
    val version = BuildConfig.VERSION_NAME + " (" + BuildConfig.VERSION_CODE + ")"
    fun install(u: Update.Ready) {
        runCatching { context.startActivity(updater.installer(u)) }.onFailure { updater.failed(Trouble.Install) }
    }
    val settings = rememberLauncherForActivityResult(ActivityResultContracts.StartActivityForResult()) {
        (updater.state.value as? Update.Ready)?.let { if (updater.allowed()) install(it) }
    }
    Column(Modifier.padding(top = 8.dp).fillMaxWidth().clip(RoundedCornerShape(20.dp)).background(Ink.raised).animateContentSize().padding(16.dp).semantics { liveRegion = LiveRegionMode.Polite }) {
        when (val u = state) {
            Update.Unknown -> {
                Action(stringResource(R.string.update_check), updater::check, Modifier.fillMaxWidth(), Icons.Refresh)
                Text(stringResource(R.string.update_check_hint), Modifier.padding(top = 10.dp), style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
            }
            Update.Asking -> Row(Modifier.heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
                CircularProgressIndicator(Modifier.size(22.dp), strokeWidth = 2.5.dp)
                Text(stringResource(R.string.update_asking), Modifier.padding(start = 14.dp), style = MaterialTheme.typography.titleSmall)
            }
            Update.Newest -> {
                Text(stringResource(R.string.update_newest), style = MaterialTheme.typography.titleSmall)
                Text(stringResource(R.string.update_newest_hint, version), Modifier.padding(top = 4.dp, bottom = 12.dp), style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
                Action(stringResource(R.string.update_check), updater::check, Modifier.fillMaxWidth())
            }
            is Update.Available -> {
                Text(stringResource(R.string.update_available, u.release.title), style = MaterialTheme.typography.titleSmall)
                u.release.changes.forEach { Text("· $it", Modifier.padding(top = 6.dp), style = MaterialTheme.typography.bodySmall, color = Ink.quiet) }
                Action(stringResource(R.string.update_download, (u.release.size / 1_000_000).toInt()), { updater.download(u.release) }, Modifier.padding(top = 14.dp).fillMaxWidth(), Icons.Save, strong = true)
            }
            is Update.Loading -> {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(stringResource(if (u.progress < 1) R.string.update_loading else R.string.update_checking, u.release.title), Modifier.weight(1f), style = MaterialTheme.typography.titleSmall)
                    Text("${(u.progress * 100).toInt()} %", style = MaterialTheme.typography.labelMedium, color = Ink.quiet)
                }
                LinearProgressIndicator({ u.progress }, Modifier.padding(vertical = 14.dp).fillMaxWidth(), drawStopIndicator = {})
                Action(stringResource(R.string.update_cancel), updater::cancel, Modifier.fillMaxWidth())
            }
            is Update.Ready -> {
                val allowed = updater.allowed()
                Text(stringResource(R.string.update_ready, u.release.title), style = MaterialTheme.typography.titleSmall)
                Text(stringResource(if (allowed) R.string.update_ready_hint else R.string.update_allow_hint), Modifier.padding(top = 4.dp, bottom = 14.dp), style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
                Action(stringResource(if (allowed) R.string.update_install else R.string.update_allow), {
                    if (updater.allowed()) install(u) else runCatching { settings.launch(updater.permission()) }.onFailure { install(u) }
                }, Modifier.fillMaxWidth(), strong = true)
            }
            is Update.Failed -> {
                val text = when (u.trouble) {
                    Trouble.Offline -> R.string.trouble_offline
                    Trouble.Server -> R.string.trouble_server
                    Trouble.Damaged -> R.string.trouble_damaged
                    Trouble.WrongApp -> R.string.trouble_app
                    Trouble.WrongSignature -> R.string.trouble_signature
                    Trouble.NoSpace -> R.string.trouble_space
                    Trouble.Install -> R.string.trouble_install
                }
                Text(stringResource(text), style = MaterialTheme.typography.bodyMedium)
                Action(stringResource(R.string.update_again), { u.release?.let { updater.download(it) } ?: updater.check() }, Modifier.padding(top = 14.dp).fillMaxWidth())
            }
        }
    }
}

@Composable
private fun Line(icon: ImageVector, title: String, note: String, onClick: () -> Unit) {
    Row(Modifier.fillMaxWidth().heightIn(min = 56.dp).clip(RoundedCornerShape(14.dp)).clickable(role = Role.Button, onClick = onClick).padding(horizontal = 4.dp), verticalAlignment = Alignment.CenterVertically) {
        Box(Modifier.size(40.dp).background(Ink.raised, CircleShape), contentAlignment = Alignment.Center) { Icon(icon, null, Modifier.size(20.dp)) }
        Column(Modifier.padding(start = 14.dp)) {
            Text(title, style = MaterialTheme.typography.titleSmall)
            if (note.isNotEmpty()) Text(note, style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
        }
    }
}
