package cz.garon.musicgenerator.ui

import android.content.Intent
import android.net.Uri
import android.os.SystemClock
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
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
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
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
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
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
import androidx.core.net.toUri
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import cz.garon.musicgenerator.BuildConfig
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Export
import cz.garon.musicgenerator.engine.Family
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.SleepTimer
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.update.Trouble
import cz.garon.musicgenerator.update.Update
import cz.garon.musicgenerator.update.Updater
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch

@OptIn(ExperimentalMaterial3Api::class)
@Composable
internal fun SheetFrame(onClose: () -> Unit, whole: Boolean, content: @Composable ColumnScope.() -> Unit) {
    ModalBottomSheet(onClose, sheetState = rememberModalBottomSheetState(skipPartiallyExpanded = whole), containerColor = Ink.sheet, contentColor = Ink.paper, scrimColor = Ink.night.copy(alpha = 0.55f), content = content)
}

@Composable
internal fun Panel(title: String, onClose: () -> Unit, trailing: @Composable () -> Unit = {}, whole: Boolean = false, content: @Composable ColumnScope.() -> Unit) {
    SheetFrame(onClose, whole) {
        Row(Modifier.fillMaxWidth().padding(horizontal = 20.dp).heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
            Text(title, Modifier.weight(1f).semantics { heading() }, style = MaterialTheme.typography.titleLarge)
            trailing()
        }
        Column(Modifier.fillMaxWidth().verticalScroll(rememberScrollState()).padding(horizontal = 20.dp).navigationBarsPadding().padding(bottom = 24.dp), content = content)
    }
}

@Composable
internal fun Hint(text: String) = Text(text, Modifier.padding(top = 2.dp, bottom = 6.dp), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium)

@Composable
fun StylesSheet(playback: Playback, tuning: Tuning, onClose: () -> Unit) {
    val catalog = playback.catalog
    var single by rememberSaveable { mutableStateOf(false) }
    Panel(stringResource(R.string.styles), onClose, trailing = {
        TextButton(onClick = onClose) { Text(stringResource(R.string.done), color = Ink.paper) }
    }, whole = true) {
        Row(Modifier.fillMaxWidth().selectableGroup().padding(vertical = 8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            for (one in listOf(false, true)) {
                val selected = single == one
                Box(
                    Modifier.weight(1f).heightIn(min = 48.dp).clip(CircleShape)
                        .background(if (selected) Ink.paper else Ink.raised)
                        .selectable(selected, role = Role.Tab) { single = one },
                    contentAlignment = Alignment.Center,
                ) {
                    Text(stringResource(if (one) R.string.styles_single else R.string.styles_mix),
                        color = if (selected) Ink.night else Ink.paper, style = MaterialTheme.typography.labelLarge)
                }
            }
        }
        val full = !single && tuning.mix.size >= Tuning.MAX_STYLES
        Hint(stringResource(when {
            single -> R.string.styles_single_hint
            full -> R.string.styles_full
            else -> R.string.styles_hint
        }))
        val percents = tuning.percents()
        if (!single && tuning.mix.size > 1) tuning.mix.forEachIndexed { i, s ->
            val style = catalog.style(s.style) ?: return@forEachIndexed
            val name = stringResource(style.title)
            Row(Modifier.fillMaxWidth().heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
                Text(name, Modifier.width(112.dp), color = style.color, style = MaterialTheme.typography.titleSmall, maxLines = 1, overflow = TextOverflow.Ellipsis)
                Track(s.weight, name, { playback.tune(playback.library.tuning.value.withShare(s.style, it)) }, Modifier.weight(1f), style.color)
                Text("${percents[i]} %", Modifier.width(48.dp).padding(start = 4.dp), style = MaterialTheme.typography.labelMedium, color = Ink.quiet, maxLines = 1)
                RoundButton(Icons.Close, stringResource(R.string.remove_style, name), { playback.toggleGenre(s.style) }, size = 48.dp, tint = Ink.quiet)
            }
        }
        Family.entries.forEach { f ->
            SectionTitle(stringResource(f.title))
            FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                catalog.styles.filter { it.family == f }.forEach { s ->
                    val on = tuning.has(s.id) && (!single || tuning.mix.size == 1)
                    Pill(stringResource(s.title), on, {
                        if (single) {
                            playback.selectGenres(Tuning.of(s.id to 1))
                            onClose()
                        } else playback.toggleGenre(s.id)
                    }, color = s.color, dot = s.color, enabled = on || !full)
                }
            }
        }
    }
}

@Composable
fun LibrarySheet(playback: Playback, tuning: Tuning, snack: SnackbarHostState, onClose: () -> Unit) {
    val res = LocalResources.current
    val context = LocalContext.current
    var naming by rememberSaveable { mutableStateOf(false) }
    val working by playback.exporting.collectAsStateWithLifecycle()
    val saver = rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("audio/mp4")) { uri: Uri? ->
        val p = playback.pendingExport ?: return@rememberLauncherForActivityResult
        playback.pendingExport = null
        if (uri == null) return@rememberLauncherForActivityResult
        val name = Words.title(res, p)
        playback.scope.launch {
            playback.exporting.value = name to 0
            val ok = runCatching {
                Export.save(context.applicationContext, playback.catalog, p, uri) {
                    playback.exporting.value = name to (it * 100).toInt()
                }
            }.isSuccess
            playback.exporting.value = null
            snack.showSnackbar(if (ok) res.getString(R.string.exported, name) else res.getString(R.string.export_failed))
        }
    }

    LibraryBrowser(playback, tuning, onClose, onName = { naming = true }, working = working) { p ->
        if (working == null) {
            playback.pendingExport = p
            saver.launch(Words.title(res, p) + ".m4a")
        }
    }
    if (naming) {
        val name = playback.library.suggestPresetName(Words.mix(res, playback.catalog, tuning, percents = false))
        NameDialog(name, { candidate -> playback.library.presets.value.any { it.name == candidate } }, { naming = false }) {
            playback.library.savePreset(it, tuning, System.currentTimeMillis())
            naming = false
        }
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
    val timer by playback.timer.collectAsStateWithLifecycle()
    Panel(stringResource(R.string.timer), onClose, whole = true) {
        when (val t = timer) {
            null -> Hint(stringResource(R.string.timer_hint))
            is SleepTimer.At -> Countdown(t.time)
            SleepTimer.EndOfPiece -> Hint(stringResource(R.string.timer_left_end))
        }
        FlowRow(Modifier.padding(top = 8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Pill(stringResource(R.string.timer_off), timer == null, { playback.sleep(null) })
            listOf(15, 30, 45, 60, 90, 120).forEach { m -> Pill(stringResource(R.string.timer_minutes, m), false, { playback.sleep(SleepTimer.At(SystemClock.elapsedRealtime() + m * 60_000L)) }) }
            Pill(stringResource(R.string.timer_end), timer == SleepTimer.EndOfPiece, { playback.sleep(SleepTimer.EndOfPiece) }, color = MaterialTheme.colorScheme.primary)
        }
    }
}

@Composable
private fun Countdown(deadline: Long) {
    var left by remember(deadline) { mutableLongStateOf(deadline - SystemClock.elapsedRealtime()) }
    WhileResumedEffect(deadline) {
        while (true) {
            left = deadline - SystemClock.elapsedRealtime()
            if (left < 1000L) break
            delay(left % 1000L + 1L)
        }
    }
    Hint(stringResource(R.string.timer_left, Words.duration(left)))
}

@Composable
fun AboutSheet(onClose: () -> Unit) {
    val context = LocalContext.current
    var licences by rememberSaveable { mutableStateOf(false) }
    fun open(url: String) = runCatching { context.startActivity(Intent(Intent.ACTION_VIEW, url.toUri()).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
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
    val state by updater.state.collectAsStateWithLifecycle()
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
