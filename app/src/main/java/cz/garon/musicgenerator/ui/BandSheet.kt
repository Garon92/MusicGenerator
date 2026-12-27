package cz.garon.musicgenerator.ui

import androidx.annotation.StringRes
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.rotate
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.SpanStyle
import androidx.compose.ui.text.buildAnnotatedString
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.text.withStyle
import androidx.compose.ui.unit.dp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Family
import cz.garon.musicgenerator.engine.Now
import cz.garon.musicgenerator.engine.Phase
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.BandPart
import cz.garon.musicgenerator.model.ChordCue
import cz.garon.musicgenerator.model.Inspiration
import cz.garon.musicgenerator.model.Tuning

// A role is a composer's choice of style. A channel carries the sound of one instrument.
private class Part(@param:StringRes val title: Int, val roles: List<Int>, val channels: List<Int>)

private val parts = mapOf(
    BandPart.Drums to Part(R.string.band_drums, listOf(0, 1, 2, 3), (Now.KICK..Now.PERC).toList()),
    BandPart.Bass to Part(R.string.band_bass, listOf(4), listOf(Now.BASS)),
    BandPart.Backing to Part(R.string.band_backing, listOf(5, 6, 7, 8, 10), listOf(Now.COMP, Now.COMP2, Now.PAD, Now.ARP, Now.STAB)),
    BandPart.Lead to Part(R.string.band_lead, listOf(9), listOf(Now.LEAD, Now.COUNTER)),
    BandPart.Harmony to Part(R.string.band_harmony, listOf(12), emptyList()),
)

@get:StringRes internal val BandPart.title get() = parts.getValue(this).title

@Composable
fun BandSheet(playback: Playback, tuning: Tuning, pulse: Pulse, phase: Phase, onClose: () -> Unit) {
    val catalog = playback.catalog
    var picker by rememberSaveable { mutableStateOf<BandPart?>(null) }
    var mixing by rememberSaveable { mutableStateOf(playback.mix.value.changed) }
    var previous by remember { mutableStateOf<Tuning?>(null) }
    val editing = picker
    fun select(part: BandPart, id: String?) {
        playback.tune(playback.library.tuning.value.withPart(part, id))
        picker = null
    }
    Panel(
        stringResource(editing?.title ?: R.string.band), onClose, whole = true,
        back = if (editing != null) ({ picker = null }) else null,
        trailing = {
            if (mixing) {
                RoundButton(Icons.Next, stringResource(R.string.next_piece), playback::next, size = 48.dp)
            } else if (editing == null) {
                RoundButton(Icons.Dice, stringResource(R.string.inspire), {
                    val current = playback.library.tuning.value
                    previous = current
                    playback.tune(Inspiration.next(catalog.styles.map { it.id }, current))
                }, size = 48.dp)
            }
            RoundButton(
                if (phase.wanted) Icons.Pause else Icons.Play, stringResource(if (phase.wanted) R.string.pause else R.string.play),
                playback::toggle, size = 48.dp, tint = Ink.night, fill = Ink.paper,
            )
        },
    ) {
        if (editing != null) {
            StylePicker(catalog, tuning, editing) { select(editing, it) }
        } else {
            val mix by playback.mix.collectAsState()
            val accent = MaterialTheme.colorScheme.primary
            Row(Modifier.fillMaxWidth().padding(vertical = 12.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Pill(stringResource(R.string.band_styles), !mixing, { mixing = false }, Modifier.weight(1f), color = accent)
                Pill(stringResource(R.string.mixer), mixing, { mixing = true }, Modifier.weight(1f), color = accent, dot = accent.takeIf { mix.changed })
            }
            if (mixing) {
                MixerPanel(playback, pulse, mix)
                return@Panel
            }
            Hint(stringResource(R.string.band_hint))
            val res = LocalResources.current
            Row(Modifier.fillMaxWidth().heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
                Text(
                    Words.mix(res, catalog, tuning, percents = false), Modifier.weight(1f),
                    style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.primary,
                )
                previous?.let { old ->
                    TextButton({
                        playback.tune(old.copy(band = playback.library.tuning.value.band))
                        previous = null
                    }) { Text(stringResource(R.string.undo)) }
                }
            }
            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                for (part in BandPart.entries) {
                    BandRow(part, catalog, tuning, pulse, phase == Phase.Playing, { picker = part }) { select(part, it) }
                }
            }
            if (tuning.band.isNotEmpty()) {
                Action(stringResource(R.string.band_unlock_all), {
                    playback.tune(playback.library.tuning.value.copy(band = emptyMap()))
                }, Modifier.padding(top = 16.dp).fillMaxWidth(), Icons.Unlocked)
            }
        }
    }
}

@Composable
private fun BandRow(part: BandPart, catalog: Catalog, tuning: Tuning, pulse: Pulse, playing: Boolean, pick: () -> Unit, select: (String?) -> Unit) {
    val info = parts.getValue(part)
    val title = stringResource(info.title)
    val res = LocalResources.current
    val locked = tuning.band[part]?.let(catalog::style)
    val live = pulse.band
    fun styles(indices: List<Int>?) = info.roles.mapNotNull { role ->
        indices?.get(role)?.let(catalog.styles::getOrNull)
    }.distinct()
    val heard = styles(live?.sources)
    val assigned = styles(live?.assigned)
    val current = heard.ifEmpty { assigned }
    val shown = locked?.let { listOf(it) } ?: current
    val primary = shown.firstOrNull()
    val color = primary?.color ?: Ink.quiet
    val instruments = info.channels.mapNotNull { live?.patches?.get(it) }
        .map(catalog::instrument).filter { it != 0 }.distinct()
    val detail = when {
        !playing || live == null -> ""
        locked != null && locked !in assigned -> if (heard.isEmpty()) stringResource(R.string.band_pending)
            else stringResource(R.string.band_heard, stringResource(heard.first().title))
        part == BandPart.Harmony -> ChordCue.label(live.chord, res.getBoolean(R.bool.english_titles))
        heard.isEmpty() || info.channels.none { live.patches[it] >= 0 } -> stringResource(R.string.band_rest)
        else -> instruments.joinToString(", ") { res.getString(it) }
    }
    val pickLabel = stringResource(R.string.band_style, title)
    Row(
        Modifier.fillMaxWidth().clip(RoundedCornerShape(18.dp)).background(Ink.raised).padding(end = 4.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Row(
            Modifier.weight(1f).clickable(role = Role.Button, onClickLabel = pickLabel, onClick = pick)
                .heightIn(min = 72.dp).padding(start = 16.dp, end = 4.dp, top = 10.dp, bottom = 10.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Column(Modifier.weight(1f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(title, Modifier.weight(1f), style = MaterialTheme.typography.titleSmall)
                    if (locked == null) Text(stringResource(R.string.auto), style = MaterialTheme.typography.labelMedium, color = Ink.quiet)
                }
                val names = shown.joinToString(" + ") { res.getString(it.title) }
                val line = buildAnnotatedString {
                    if (names.isNotEmpty()) withStyle(SpanStyle(color = color)) { append(names) }
                    if (detail.isNotEmpty()) {
                        if (names.isNotEmpty()) append(" · ")
                        append(detail)
                    }
                    if (names.isEmpty() && detail.isEmpty()) append(res.getString(R.string.band_choose))
                }
                Text(line, style = MaterialTheme.typography.bodyMedium, color = Ink.quiet, maxLines = 1, overflow = TextOverflow.Ellipsis)
                if (info.channels.isNotEmpty()) Meter(info.channels, pulse, color)
            }
            Icon(Icons.Down, null, Modifier.padding(start = 8.dp).size(18.dp).rotate(-90f), tint = Ink.quiet)
        }
        // Auto may combine several grooves. A single tap can keep a single source;
        // for a combination, ask which style the listener wants to take over.
        val keep = current.singleOrNull()?.takeIf { it.supports(part) }
        when {
            locked != null -> RoundButton(Icons.Locked, stringResource(R.string.band_unlock, title), { select(null) }, size = 48.dp, tint = color)
            keep != null -> RoundButton(Icons.Unlocked, stringResource(R.string.band_lock, title, stringResource(keep.title)), { select(keep.id) }, size = 48.dp, tint = Ink.quiet)
            else -> RoundButton(Icons.Plus, pickLabel, pick, size = 48.dp, tint = Ink.quiet)
        }
    }
}

@Composable
internal fun Meter(channels: List<Int>, pulse: Pulse, color: Color) {
    Canvas(Modifier.padding(top = 6.dp).fillMaxWidth().height(3.dp)) {
        pulse.frame
        val level = channels.maxOf { pulse.level[it] }
        val cap = CornerRadius(size.height)
        drawRoundRect(Ink.line, cornerRadius = cap)
        if (level > 0) drawRoundRect(color, size = Size(size.width * level, size.height), cornerRadius = cap)
    }
}

@Composable
private fun StylePicker(catalog: Catalog, tuning: Tuning, part: BandPart, choose: (String?) -> Unit) {
    val selected = tuning.band[part]
    val choices = remember(catalog, part) { catalog.styles.filter { it.supports(part) } }
    @Composable
    fun group(@StringRes title: Int, styles: List<Style>) {
        if (styles.isEmpty()) return
        SectionTitle(stringResource(title))
        FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            for (s in styles) Pill(stringResource(s.title), selected == s.id, { choose(s.id) }, color = s.color, dot = s.color)
        }
    }
    Hint(stringResource(R.string.band_pick))
    Pill(stringResource(R.string.auto), selected == null, { choose(null) }, Modifier.padding(top = 6.dp))
    group(R.string.band_mix, choices.filter { tuning.has(it.id) })
    Family.entries.forEach { f -> group(f.title, choices.filter { it.family == f && !tuning.has(it.id) }) }
}
