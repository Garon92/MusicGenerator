package cz.garon.musicgenerator.ui

import androidx.annotation.StringRes
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.produceState
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.unit.dp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.ListeningMix
import cz.garon.musicgenerator.model.MixPart
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.SongMap
import kotlin.math.roundToInt

private class Strip(@param:StringRes val title: Int, val color: Color, val channels: List<Int>)

private val strips = mapOf(
    MixPart.Drums to Strip(R.string.band_drums, Color(0xFFFFA269), (Now.KICK..Now.PERC).toList() + Now.TIMPANI),
    MixPart.Bass to Strip(R.string.band_bass, Color(0xFFC9A3FF), listOf(Now.BASS)),
    MixPart.Backing to Strip(R.string.band_backing, Color(0xFF72D8DF), (Now.COMP..Now.ARP).toList() + (Now.STAB until Now.TIMPANI)),
    MixPart.Lead to Strip(R.string.band_lead, Color(0xFFFF93BD), listOf(Now.LEAD, Now.COUNTER)),
)

internal fun ListeningMix.heard(channel: Int) = strips.any { (part, strip) -> channel in strip.channels && effective(part) > 0 }

@Composable
private fun mixLabel(mix: ListeningMix): String = when {
    mix.silent -> stringResource(R.string.mix_silent)
    mix.solo != null -> stringResource(R.string.mix_solo_part, stringResource(strips.getValue(mix.solo).title))
    else -> stringResource(R.string.mix_custom)
}

@Composable
internal fun MixIndicator(mix: ListeningMix, onClick: () -> Unit, modifier: Modifier) {
    val c = if (mix.silent) Color(0xFFFFAC8C) else MaterialTheme.colorScheme.primary
    Row(
        modifier.clip(RoundedCornerShape(24.dp)).background(Ink.raised)
            .clickable(role = Role.Button, onClickLabel = stringResource(R.string.mixer), onClick = onClick)
            .heightIn(min = 40.dp).padding(horizontal = 16.dp),
        horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically,
    ) {
        Icon(if (mix.silent) Icons.Mute else Icons.Band, null, Modifier.size(18.dp), tint = c)
        Text(mixLabel(mix), color = c, style = MaterialTheme.typography.labelLarge)
    }
}

@Composable
internal fun MixerPanel(playback: Playback, pulse: Pulse, mix: ListeningMix) {
    DisposableEffect(playback) {
        playback.mixing(true)
        onDispose { playback.mixing(false) }
    }
    val piece by playback.piece.collectAsState()
    val map by produceState<SongMap?>(null, piece) {
        value = null
        value = piece?.let { playback.map(it) }
    }
    val empty = mix.silent || map?.audible(mix) == false
    Hint(stringResource(R.string.mix_hint))
    if (empty) Text(stringResource(if (mix.silent) R.string.mix_silent else R.string.mix_no_parts), color = Color(0xFFFFAC8C))
    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
        for ((part, strip) in strips) {
            val present = remember(map, part) { map?.bars?.any { it.parts and (1 shl part.ordinal) != 0 } != false }
            MixRow(part, strip, pulse, mix, present, playback::setMix)
        }
    }
    Action(stringResource(R.string.mix_reset), { playback.setMix(ListeningMix()) }, Modifier.padding(top = 16.dp).fillMaxWidth(), Icons.Refresh)
}

@Composable
private fun MixRow(part: MixPart, strip: Strip, pulse: Pulse, mix: ListeningMix, present: Boolean, change: (ListeningMix) -> Unit) {
    val title = stringResource(strip.title)
    val solo = mix.solo == part
    val muted = !solo && (mix.muted(part) || mix.level(part) == 0)
    val value = if (solo) mix.effective(part) else mix.level(part)
    val quiet = mix.effective(part) == 0
    val color = if (quiet) Ink.quiet else strip.color
    val percent = "$value %"
    val soloLabel = stringResource(R.string.mix_solo_part, title)
    Column {
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            Column(Modifier.weight(1f)) {
                Text(title, color = color, style = MaterialTheme.typography.titleSmall)
                if (present) Meter(strip.channels, pulse, color)
                else Text(stringResource(R.string.mix_absent), color = Ink.quiet, style = MaterialTheme.typography.labelSmall)
            }
            TextButton({ change(mix.withLevel(part, 100)) }) {
                Text(percent, color = color, style = MaterialTheme.typography.labelLarge)
            }
            RoundButton(
                if (muted) Icons.Mute else Icons.Sound, stringResource(if (muted) R.string.mix_unmute else R.string.mix_mute, title),
                { change(mix.toggleMute(part)) }, size = 48.dp, tint = if (muted) Ink.night else Ink.paper,
                fill = if (muted) strip.color else Color.Transparent,
            )
            Pill(stringResource(R.string.mix_solo), solo, { change(mix.toggleSolo(part)) },
                Modifier.semantics { contentDescription = soloLabel }, color = strip.color)
        }
        Track(
            value / 150f, quiet, title, { change(mix.withLevel(part, (it * 150).roundToInt())) },
            Modifier.semantics { stateDescription = percent }, strip.color, unity = 2f / 3f,
        )
    }
}

@Composable
internal fun MixDialog(playback: Playback, piece: Piece, mix: ListeningMix, close: () -> Unit, save: (ListeningMix) -> Unit) {
    val audible by produceState<Boolean?>(null, piece, mix) {
        value = !mix.silent && playback.map(piece)?.audible(mix) == true
    }
    AlertDialog(
        close,
        title = { Text(stringResource(R.string.mix_export_title), style = MaterialTheme.typography.titleMedium) },
        text = {
            Column(Modifier.verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text(stringResource(if (audible == false) R.string.mix_export_silent else R.string.mix_export_hint))
                for ((part, strip) in strips) {
                    val level = mix.effective(part)
                    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
                        Text(stringResource(strip.title), color = if (level > 0) strip.color else Ink.quiet)
                        Text("$level %")
                    }
                }
            }
        },
        confirmButton = {
            Column(horizontalAlignment = Alignment.CenterHorizontally) {
                Button({ save(mix) }, Modifier.fillMaxWidth(), enabled = audible == true) { Text(stringResource(R.string.mix_custom)) }
                OutlinedButton({ save(ListeningMix()) }, Modifier.fillMaxWidth()) { Text(stringResource(R.string.mix_original)) }
                TextButton(close) { Text(stringResource(R.string.cancel), color = Ink.quiet) }
            }
        },
        containerColor = Ink.raised,
    )
}
