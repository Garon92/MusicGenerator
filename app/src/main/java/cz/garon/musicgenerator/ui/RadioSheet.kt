package cz.garon.musicgenerator.ui

import androidx.activity.compose.BackHandler
import androidx.annotation.StringRes
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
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
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.res.pluralStringResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.compose.LocalLifecycleOwner
import androidx.lifecycle.repeatOnLifecycle
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Dial
import cz.garon.musicgenerator.model.RadioMode
import cz.garon.musicgenerator.model.RadioSession
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.canFocus
import kotlinx.coroutines.delay
import kotlin.math.roundToInt

@get:StringRes internal val RadioMode.title get() = when (this) {
    RadioMode.Nearby -> R.string.radio_nearby
    RadioMode.Explore -> R.string.radio_explore
    RadioMode.Focus -> R.string.radio_focus
}

@Composable
internal fun RadioSheet(playback: Playback, onClose: () -> Unit) {
    val radio by playback.radio.collectAsState()
    val session = radio
    var editing by rememberSaveable { mutableStateOf(false) }
    val live = session != null && !editing
    SheetFrame(onClose, whole = true) {
        BackHandler(enabled = editing) { editing = false }
        Row(Modifier.fillMaxWidth().padding(horizontal = 12.dp), verticalAlignment = Alignment.CenterVertically) {
            if (editing) RoundButton(Icons.Back, stringResource(R.string.radio_back), { editing = false }, size = 48.dp)
            else Icon(Icons.Radio, null, Modifier.padding(horizontal = 10.dp).size(26.dp), tint = MaterialTheme.colorScheme.primary)
            Text(stringResource(R.string.radio), Modifier.weight(1f).semantics { heading() }, style = MaterialTheme.typography.titleLarge)
            if (live) TextButton({ editing = true }) { Text(stringResource(R.string.radio_edit)) }
            RoundButton(Icons.Close, stringResource(R.string.radio_close), onClose, size = 48.dp)
        }
        Column(Modifier.fillMaxWidth().navigationBarsPadding().padding(start = 20.dp, end = 20.dp, bottom = 16.dp, top = 8.dp)) {
            if (live && session != null) {
                var left by remainingBars(playback, session)
                val advance: @Composable () -> Unit = {
                    AdvanceButton(session.mode, left > 0) {
                        // A transition may already be buffered since the last countdown tick.
                        if (playback.radioLeft() > 0) playback.advanceRadio()
                        left = -1
                    }
                }
                RadioColumns(
                    first = { wide -> Preview(playback, session, left) { if (!wide) advance() } },
                    second = { wide ->
                        if (wide) advance()
                        SectionTitle(stringResource(R.string.radio_stop))
                        Action(stringResource(R.string.radio_keep), {
                            playback.stopRadio(restore = false)
                            onClose()
                        }, Modifier.fillMaxWidth())
                        Action(stringResource(R.string.radio_restore), {
                            playback.stopRadio(restore = true)
                            onClose()
                        }, Modifier.fillMaxWidth().padding(top = 8.dp), Icons.Refresh)
                        val home = Words.mix(LocalResources.current, playback.catalog, session.home)
                        Text(home, Modifier.padding(top = 8.dp), color = Ink.quiet, style = MaterialTheme.typography.bodySmall)
                    },
                )
            } else {
                val tuning by playback.library.tuning.collectAsState()
                val focus = (session?.home ?: tuning).canFocus
                var choice by rememberSaveable { mutableStateOf(session?.mode ?: RadioMode.Nearby) }
                val mode = if (!focus && choice == RadioMode.Focus) RadioMode.Nearby else choice
                var bars by rememberSaveable { mutableIntStateOf(session?.bars ?: 16) }
                val changed = session == null || mode != session.mode || bars != session.bars
                // Keep the action on screen even in a short landscape window.
                Box(Modifier.weight(1f, fill = false)) {
                    RadioColumns(
                        first = { Modes(mode, focus) { choice = it } },
                        second = {
                            Interval(bars) { bars = it }
                            Text(stringResource(R.string.radio_hint), Modifier.padding(top = 12.dp), style = MaterialTheme.typography.bodyMedium, color = Ink.quiet)
                        },
                    )
                }
                Spacer(Modifier.height(14.dp))
                val starting = session == null
                val label = when {
                    starting -> R.string.radio_play
                    changed -> R.string.radio_apply
                    else -> R.string.radio_back
                }
                Action(stringResource(label), {
                    if (changed) playback.startRadio(mode, bars)
                    editing = false
                }, Modifier.fillMaxWidth(), if (starting) Icons.Play else Icons.Check, strong = true)
            }
        }
    }
}

/** Keep the two groups side by side when rotating a phone. */
@Composable
private fun RadioColumns(first: @Composable (Boolean) -> Unit, second: @Composable (Boolean) -> Unit) {
    BoxWithConstraints(Modifier.fillMaxWidth()) {
        val scroll = Modifier.verticalScroll(rememberScrollState())
        if (maxWidth >= 500.dp && maxHeight < 500.dp) {
            Row(scroll, horizontalArrangement = Arrangement.spacedBy(20.dp)) {
                Column(Modifier.weight(1f)) { first(true) }
                Column(Modifier.weight(1f)) { second(true) }
            }
        } else {
            Column(scroll) {
                first(false)
                second(false)
            }
        }
    }
}

@Composable
private fun Modes(mode: RadioMode, focus: Boolean, select: (RadioMode) -> Unit) {
    Column(Modifier.fillMaxWidth().selectableGroup()) {
        for (choice in RadioMode.entries) {
            val selected = choice == mode
            val enabled = choice != RadioMode.Focus || focus
            val description = when (choice) {
                RadioMode.Nearby -> R.string.radio_nearby_hint
                RadioMode.Explore -> R.string.radio_explore_hint
                RadioMode.Focus -> if (enabled) R.string.radio_focus_hint else R.string.radio_focus_disabled
            }
            Row(
                Modifier.fillMaxWidth().clip(RoundedCornerShape(18.dp))
                    .background(if (selected) Ink.raised else Color.Transparent)
                    .selectable(selected, enabled = enabled, role = Role.RadioButton) { select(choice) }.padding(12.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Column(Modifier.weight(1f)) {
                    Text(stringResource(choice.title), style = MaterialTheme.typography.titleSmall, color = if (enabled) Ink.paper else Ink.faint)
                    Text(stringResource(description), style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
                }
                Spacer(Modifier.width(10.dp))
                if (selected) {
                    Icon(Icons.Check, null, Modifier.size(24.dp).background(MaterialTheme.colorScheme.primary, CircleShape).padding(2.dp), tint = Ink.night)
                } else Box(Modifier.size(24.dp).border(1.dp, if (enabled) Ink.faint else Ink.line, CircleShape))
            }
        }
    }
}

@Composable
private fun Interval(bars: Int, select: (Int) -> Unit) {
    SectionTitle(stringResource(R.string.radio_interval))
    Row(Modifier.fillMaxWidth().selectableGroup(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        for (n in listOf(8, 16, 32, 64)) {
            val selected = n == bars
            val label = pluralStringResource(R.plurals.radio_every, n, n)
            Box(
                Modifier.weight(1f).heightIn(min = 48.dp).clip(RoundedCornerShape(24.dp))
                    .background(if (selected) Ink.paper else Ink.raised)
                    .selectable(selected, role = Role.RadioButton) { select(n) }
                    .semantics { contentDescription = label },
                contentAlignment = Alignment.Center,
            ) {
                Text(n.toString(), style = MaterialTheme.typography.labelLarge, color = if (selected) Ink.night else Ink.paper)
            }
        }
    }
}

@Composable
private fun remainingBars(playback: Playback, session: RadioSession): androidx.compose.runtime.MutableIntState {
    val left = remember(session) { mutableIntStateOf(playback.radioLeft()) }
    val owner = LocalLifecycleOwner.current
    LaunchedEffect(session, owner) {
        owner.lifecycle.repeatOnLifecycle(Lifecycle.State.STARTED) {
            while (true) {
                left.intValue = playback.radioLeft()
                delay(1000)
            }
        }
    }
    return left
}

@Composable
private fun Preview(playback: Playback, session: RadioSession, left: Int, action: @Composable () -> Unit) {
    val next = session.upcoming.first()
    val focusing = session.mode == RadioMode.Focus
    val accent = MaterialTheme.colorScheme.primary
    Column(Modifier.fillMaxWidth().background(Ink.raised, RoundedCornerShape(20.dp)).padding(16.dp)) {
        Text(stringResource(session.mode.title) + " · " + pluralStringResource(R.plurals.radio_every, session.bars, session.bars), style = MaterialTheme.typography.labelLarge, color = accent)
        val title = if (left > 0) pluralStringResource(R.plurals.radio_left, left, left) else stringResource(R.string.radio_switching)
        Text(title, Modifier.padding(top = 6.dp, bottom = 14.dp), style = MaterialTheme.typography.titleMedium)
        if (focusing) FocusTargets(session.home, next) else {
            Column(Modifier.heightIn(min = 105.dp)) { NextMix(playback.catalog, next) }
            for ((i, later) in session.upcoming.drop(1).withIndex()) {
                Row(Modifier.fillMaxWidth().padding(top = 8.dp), verticalAlignment = Alignment.CenterVertically) {
                    Text(stringResource(if (i == 0) R.string.radio_later else R.string.radio_after),
                        Modifier.width(46.dp), style = MaterialTheme.typography.bodySmall, color = Ink.quiet)
                    Row(Modifier.weight(1f).height(7.dp).clip(CircleShape), horizontalArrangement = Arrangement.spacedBy(2.dp)) {
                        for (share in later.mix) Box(Modifier.weight(share.weight).height(7.dp).background(playback.catalog.color(share.style)))
                    }
                    Text(Words.mix(LocalResources.current, playback.catalog, later, percents = false),
                        Modifier.padding(start = 10.dp).weight(2.4f), style = MaterialTheme.typography.bodySmall)
                }
            }
        }
        action()
    }
}

@Composable
private fun AdvanceButton(mode: RadioMode, enabled: Boolean, onClick: () -> Unit) {
    Button(
        onClick = onClick,
        enabled = enabled,
        modifier = Modifier.padding(top = 14.dp).fillMaxWidth().heightIn(min = 48.dp),
        colors = ButtonDefaults.buttonColors(containerColor = Ink.paper, contentColor = Ink.night),
    ) {
        Icon(Icons.Next, null, Modifier.size(20.dp))
        Spacer(Modifier.width(8.dp))
        Text(stringResource(if (mode == RadioMode.Focus) R.string.radio_change_now else R.string.radio_next))
    }
}

@Composable
private fun NextMix(catalog: Catalog, next: Tuning) {
    Row(Modifier.fillMaxWidth().height(10.dp).clip(CircleShape), horizontalArrangement = Arrangement.spacedBy(2.dp)) {
        for (share in next.mix) Box(Modifier.weight(share.weight).height(10.dp).background(catalog.color(share.style)))
    }
    val percents = next.percents()
    for ((i, share) in next.mix.withIndex()) {
        Row(Modifier.fillMaxWidth().padding(top = 8.dp), verticalAlignment = Alignment.CenterVertically) {
            Box(Modifier.size(9.dp).background(catalog.color(share.style), CircleShape))
            val title = catalog.style(share.style)?.let { stringResource(it.title) } ?: share.style
            Text(title, Modifier.weight(1f).padding(horizontal = 10.dp), style = MaterialTheme.typography.titleSmall)
            Text("${percents[i]} %", style = MaterialTheme.typography.labelLarge)
        }
    }
}

@Composable
private fun FocusTargets(home: Tuning, next: Tuning) {
    val targets = listOf(
        Dial.Energy to R.string.dial_Energy, Dial.Density to R.string.dial_Density,
        Dial.Melody to R.string.dial_Melody, Dial.Surprise to R.string.dial_Surprise,
    )
    for ((dial, label) in targets) {
        if (dial in home.dials) continue
        val value = next.dials[dial] ?: continue
        Row(Modifier.fillMaxWidth().padding(vertical = 3.dp), verticalAlignment = Alignment.CenterVertically) {
            Text(stringResource(label), Modifier.weight(1.4f), style = MaterialTheme.typography.labelLarge)
            Box(Modifier.weight(1f).height(6.dp).clip(CircleShape).background(Ink.line)) {
                Box(Modifier.fillMaxWidth(value).height(6.dp).background(MaterialTheme.colorScheme.primary, CircleShape))
            }
            Text("${(value * 100).roundToInt()} %", Modifier.padding(start = 10.dp), style = MaterialTheme.typography.labelLarge)
        }
    }
}
