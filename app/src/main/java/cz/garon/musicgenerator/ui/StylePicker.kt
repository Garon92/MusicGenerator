package cz.garon.musicgenerator.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.navigationBarsPadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Family
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.Tuning

@Composable
fun StylesSheet(playback: Playback, tuning: Tuning, onClose: () -> Unit) {
    val catalog = playback.catalog
    var single by rememberSaveable { mutableStateOf(false) }
    var expanded by rememberSaveable { mutableStateOf(false) }
    var query by rememberSaveable { mutableStateOf("") }
    val list = rememberLazyListState()
    val focus = LocalFocusManager.current
    val resources = LocalResources.current
    val full = !single && tuning.mix.size >= Tuning.MAX_STYLES
    val searching = query.isNotBlank()
    val groups = when {
        !expanded -> emptyMap()
        !searching -> catalog.more
        else -> remember(catalog, query, resources.configuration.locales[0]) {
            val term = query.searchable().replace(" ", "")
            catalog.styles.filter {
                resources.getString(it.title).searchable().replace(" ", "").contains(term) || it.id.contains(term)
            }.groupBy { it.family }
        }
    }

    fun select(style: Style) {
        focus.clearFocus()
        if (single) {
            playback.selectGenres(Tuning.of(style.id to 1))
            onClose()
        } else playback.toggleGenre(style.id)
    }

    SheetFrame(onClose, whole = true) {
        BoxWithConstraints(Modifier.fillMaxWidth().navigationBarsPadding().padding(horizontal = 20.dp)) {
            val compact = maxHeight < 340.dp
            val small = maxHeight < 640.dp || maxWidth < 360.dp
            val preview = with(LocalDensity.current) { 108.dp.roundToPx() }
            fun search(value: String) {
                query = value
                // Leave the matches above the keyboard even if the tabs need to scroll.
                list.requestScrollToItem(if (compact && value.isNotBlank()) 1 else 0)
            }

            fun collapse() {
                focus.clearFocus()
                expanded = false
                search("")
            }

            Column(Modifier.fillMaxWidth()) {
                if (!compact || !expanded) StyleHeader(expanded, ::collapse, onClose)
                if (!compact) StyleMode(single, tuning.mix.size) { single = it }
                if (expanded) {
                    val hint = stringResource(R.string.styles_search)
                    OutlinedTextField(
                        query, ::search,
                        modifier = Modifier.fillMaxWidth().padding(vertical = 4.dp).semantics { contentDescription = hint },
                        placeholder = { Text(hint, style = MaterialTheme.typography.bodyMedium) },
                        trailingIcon = if (query.isEmpty()) null else ({
                            RoundButton(Icons.Close, stringResource(R.string.library_clear), { search("") }, size = 48.dp, tint = Ink.quiet)
                        }),
                        singleLine = true,
                        shape = RoundedCornerShape(16.dp),
                        keyboardOptions = KeyboardOptions(imeAction = ImeAction.Search),
                        keyboardActions = KeyboardActions(onSearch = { focus.clearFocus() }),
                    )
                }
                LazyColumn(
                    Modifier.fillMaxWidth().weight(1f, fill = expanded), state = list,
                    contentPadding = PaddingValues(bottom = 24.dp),
                ) {
                    if (compact) item("mode") {
                        if (expanded) StyleHeader(true, ::collapse, onClose)
                        StyleMode(single, tuning.mix.size) { single = it }
                    }
                    if (!searching) {
                        item("selection") { StyleSelection(playback, tuning, single, full) }
                        item("featured") {
                            // A selection from the full list stays accessible when folded.
                            val pinned = if (expanded) emptyList() else tuning.mix.mapNotNull { catalog.style(it.style) }
                                .filterNot { it in catalog.featured }
                            StyleButtons(catalog.featured + pinned, tuning, single, full, ::select)
                        }
                    }
                    if (!expanded) {
                        item("expand") {
                            Action(stringResource(R.string.styles_more, catalog.styles.size), {
                                expanded = true
                                // Let the first extra group peek out below the basic list.
                                val featuredIndex = if (compact) 2 else 1
                                if (small) list.requestScrollToItem(featuredIndex + 1, -preview)
                                else list.requestScrollToItem(featuredIndex)
                            }, Modifier.fillMaxWidth().padding(top = 16.dp), Icons.Down)
                        }
                    } else if (groups.isEmpty()) {
                        item("none") { Hint(stringResource(R.string.styles_none)) }
                    } else {
                        for (family in Family.entries) {
                            val styles = groups[family] ?: continue
                            item(family.name) {
                                SectionTitle(stringResource(family.title), Modifier.semantics { heading() })
                                StyleButtons(styles, tuning, single, full, ::select)
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun StyleHeader(expanded: Boolean, collapse: () -> Unit, onClose: () -> Unit) {
    Row(Modifier.fillMaxWidth().heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
        Text(stringResource(R.string.styles), Modifier.weight(1f).semantics { heading() },
            style = MaterialTheme.typography.titleLarge)
        if (expanded) {
            TextButton(onClick = collapse) { Text(stringResource(R.string.styles_less), color = Ink.quiet) }
        }
        TextButton(onClick = onClose) { Text(stringResource(R.string.done), color = Ink.paper) }
    }
}

@Composable
private fun StyleButtons(styles: List<Style>, tuning: Tuning, single: Boolean, full: Boolean, select: (Style) -> Unit) {
    FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
        for (style in styles) {
            val selected = tuning.has(style.id) && (!single || tuning.mix.size == 1)
            Pill(stringResource(style.title), selected, { select(style) },
                color = style.color, dot = style.color, enabled = selected || !full)
        }
    }
}

@Composable
private fun StyleMode(single: Boolean, count: Int, setSingle: (Boolean) -> Unit) {
    Row(Modifier.fillMaxWidth().selectableGroup().padding(vertical = 8.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        for (one in listOf(false, true)) {
            val selected = single == one
            Box(
                Modifier.weight(1f).heightIn(min = 48.dp).clip(CircleShape)
                    .background(if (selected) Ink.paper else Ink.raised)
                    .selectable(selected, role = Role.Tab) { setSingle(one) },
                contentAlignment = Alignment.Center,
            ) {
                val label = when {
                    one -> stringResource(R.string.styles_single)
                    single -> stringResource(R.string.styles_mix)
                    else -> stringResource(R.string.styles_mix_count, count, Tuning.MAX_STYLES)
                }
                Text(label, color = if (selected) Ink.night else Ink.paper, style = MaterialTheme.typography.labelLarge)
            }
        }
    }
}

@Composable
private fun StyleSelection(playback: Playback, tuning: Tuning, single: Boolean, full: Boolean) {
    val catalog = playback.catalog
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
}
