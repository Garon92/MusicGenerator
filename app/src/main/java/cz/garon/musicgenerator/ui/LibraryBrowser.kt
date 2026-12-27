package cz.garon.musicgenerator.ui

import android.content.res.Resources
import android.text.format.DateFormat
import androidx.annotation.StringRes
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.navigationBarsPadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.text.TextAutoSize
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.saveable.Saver
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.platform.LocalResources
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.READY_MADE
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import java.time.LocalDate
import java.time.ZoneId
import java.time.format.DateTimeFormatter
import java.time.format.FormatStyle
import java.util.Date

private enum class LibraryTab(@param:StringRes val title: Int) {
    Presets(R.string.tab_presets), Favourites(R.string.tab_favourites), History(R.string.tab_history)
}

@Composable
internal fun LibraryBrowser(
    playback: Playback,
    tuning: Tuning,
    onClose: () -> Unit,
    onName: () -> Unit,
    working: Pair<String, Int>?,
    onExport: (Piece) -> Unit,
) {
    // These states outlive the list while a map is open.
    var tab by rememberSaveable { mutableStateOf(LibraryTab.Presets) }
    var favouriteQuery by rememberSaveable { mutableStateOf("") }
    var historyQuery by rememberSaveable { mutableStateOf("") }
    val presetList = rememberLazyListState()
    val favouriteList = rememberLazyListState()
    val historyList = rememberLazyListState()
    // Keep only an identifier in saved state. Recordings can be large.
    val mapSaver = Saver<LibraryHit?, LongArray>(
        save = { hit -> hit?.let { longArrayOf(it.piece.seed, it.piece.at, it.change?.bar?.toLong() ?: -1L) } },
        restore = { id ->
            val entries = if (tab == LibraryTab.History) playback.library.history else playback.library.favourites
            entries.value.find { it.seed == id[0] && it.at == id[1] }?.let { song ->
                LibraryHit(song, song.changes.find { it.bar == id[2].toInt() })
            }
        },
    )
    var map by rememberSaveable(stateSaver = mapSaver) { mutableStateOf<LibraryHit?>(null) }
    val opened = map
    if (opened != null) {
        SongMapSheet(
            playback, opened.piece, onClose = { map = null },
            onPlay = { bar -> playback.replay(opened.piece, bar); onClose() },
            initialBar = opened.change?.bar, fromLibrary = true,
        )
        return
    }

    val presets by playback.library.presets.collectAsState()
    val favourites by playback.library.favourites.collectAsState()
    val history by playback.library.history.collectAsState()
    val playing by playback.piece.collectAsState()
    val res = LocalResources.current
    val locale = res.configuration.locales[0]
    val state = when (tab) {
        LibraryTab.Presets -> presetList
        LibraryTab.Favourites -> favouriteList
        LibraryTab.History -> historyList
    }
    val recent = tab == LibraryTab.History
    val query = if (recent) historyQuery else favouriteQuery
    val pieces = when (tab) {
        LibraryTab.Presets -> emptyList()
        LibraryTab.Favourites -> favourites
        LibraryTab.History -> history
    }
    val catalog = playback.catalog
    val hits = remember(pieces, query, locale) {
        LibrarySearch(
            title = { Words.title(res, it) },
            style = { id -> catalog.style(id)?.let { res.getString(it.title) } ?: id },
            mood = { res.getString(MOODS[it]) },
            part = { res.getString(it.title) },
        ).find(pieces, query)
    }
    val context = LocalContext.current
    val zone = ZoneId.systemDefault()
    val today = LocalDate.now(zone)
    val clock = remember(context, locale, zone) { DateFormat.getTimeFormat(context) }
    val date = remember(locale) { DateTimeFormatter.ofLocalizedDate(FormatStyle.MEDIUM).withLocale(locale) }

    fun use(t: Tuning) {
        playback.tune(t)
        playback.play()
        onClose()
    }

    fun search(value: String) {
        if (recent) historyQuery = value else favouriteQuery = value
        state.requestScrollToItem(0)
    }

    fun LazyListScope.songs(group: List<LibraryHit>) {
        // History has at most one row per seed. Favourites can contain several versions.
        items(group, key = if (recent) ({ hit: LibraryHit -> hit.piece.seed }) else null) { hit ->
            val p = hit.piece
            val liked = !recent || favourites.any { it.sameVersion(p) }
            Item(
                catalog, Words.title(res, p), p.tuning, playing?.sameVersion(p) == true,
                onClick = { playback.replay(p); onClose() }, song = true,
                time = if (recent && p.at > 0) clock.format(Date(p.at)) else null,
                change = hit.change ?: p.changes.lastOrNull(),
            ) {
                RoundButton(Icons.Map, stringResource(R.string.open_map), { map = hit }, size = 48.dp)
                RoundButton(Icons.Save, stringResource(R.string.export), { onExport(p) }, size = 48.dp, tint = Ink.quiet)
                RoundButton(
                    if (liked) Icons.HeartFull else Icons.Heart,
                    stringResource(if (liked) R.string.favourite_remove else R.string.favourite_add),
                    { playback.library.toggleFavourite(p) }, size = 48.dp,
                    tint = if (liked) MaterialTheme.colorScheme.primary else Ink.quiet,
                )
            }
        }
    }

    SheetFrame(onClose, whole = true) {
        BoxWithConstraints(Modifier.fillMaxWidth().navigationBarsPadding().padding(horizontal = 16.dp)) {
            val focus = LocalFocusManager.current
            val availableHeight = maxHeight
            Column(Modifier.fillMaxWidth()) {
                // Keep the search field and results in reach above the landscape keyboard.
                if (availableHeight >= 340.dp) {
                    Text(stringResource(R.string.library), Modifier.padding(start = 4.dp, bottom = 10.dp).semantics { heading() }, style = MaterialTheme.typography.titleLarge)
                }
                if (availableHeight >= 156.dp || tab == LibraryTab.Presets) {
                    LibraryTabs(tab) {
                        focus.clearFocus()
                        tab = it
                    }
                }
                if (tab != LibraryTab.Presets) {
                    val hint = stringResource(R.string.library_search)
                    OutlinedTextField(
                        query, ::search,
                        modifier = Modifier.fillMaxWidth().padding(vertical = 6.dp).semantics { contentDescription = hint },
                        placeholder = { Text(hint, style = MaterialTheme.typography.bodyMedium, maxLines = 1, overflow = TextOverflow.Ellipsis) },
                        trailingIcon = if (query.isEmpty()) null else ({
                            RoundButton(Icons.Close, stringResource(R.string.library_clear), { search("") }, size = 48.dp, tint = Ink.quiet)
                        }),
                        singleLine = true,
                        shape = RoundedCornerShape(16.dp),
                        keyboardOptions = KeyboardOptions(imeAction = ImeAction.Search),
                        keyboardActions = KeyboardActions(onSearch = { focus.clearFocus() }),
                    )
                }
                working?.let { (name, percent) -> Hint(stringResource(R.string.exporting, name, percent)) }
                key(tab) {
                    LazyColumn(
                        Modifier.fillMaxWidth().weight(1f), state = state,
                        contentPadding = PaddingValues(top = 6.dp, bottom = 24.dp),
                    ) {
                        when {
                            tab == LibraryTab.Presets -> {
                                item { Action(stringResource(R.string.preset_save), onName, Modifier.fillMaxWidth().padding(vertical = 6.dp), Icons.Plus) }
                                if (presets.isNotEmpty()) {
                                    item { SectionTitle(stringResource(R.string.mine)) }
                                    items(presets) { p ->
                                        Item(catalog, p.name, p.tuning, tuning == p.tuning, { use(p.tuning) }) {
                                            RoundButton(Icons.Trash, stringResource(R.string.delete), { playback.library.delete(p) }, size = 48.dp, tint = Ink.quiet)
                                        }
                                    }
                                    item { SectionTitle(stringResource(R.string.ready_made)) }
                                }
                                items(READY_MADE) { p -> Item(catalog, stringResource(p.title), p.tuning, tuning == p.tuning, { use(p.tuning) }) }
                            }
                            pieces.isEmpty() -> item { Hint(stringResource(if (recent) R.string.history_empty else R.string.favourites_empty)) }
                            hits.isEmpty() -> item { Hint(stringResource(R.string.library_no_match)) }
                            recent -> {
                                hits.groupBy { it.piece.playedOn(zone) }.forEach { (day, group) ->
                                    val label = when (day) {
                                        null -> res.getString(R.string.library_earlier)
                                        today -> res.getString(R.string.library_today)
                                        today.minusDays(1) -> res.getString(R.string.library_yesterday)
                                        else -> date.format(day)
                                    }
                                    item(key = "date-$day") {
                                        Text(label, Modifier.padding(start = 6.dp, top = 10.dp, bottom = 4.dp).semantics { heading() }, style = MaterialTheme.typography.titleMedium)
                                    }
                                    songs(group)
                                }
                            }
                            else -> songs(hits)
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun LibraryTabs(tab: LibraryTab, select: (LibraryTab) -> Unit) {
    Row(Modifier.fillMaxWidth().selectableGroup(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
        for (page in LibraryTab.entries) {
            val selected = page == tab
            Row(
                Modifier.weight(1f).heightIn(min = 48.dp).clip(RoundedCornerShape(24.dp))
                    .background(if (selected) Ink.paper else Ink.raised)
                    .selectable(selected, role = Role.Tab) { select(page) }.padding(horizontal = 4.dp),
                horizontalArrangement = Arrangement.Center, verticalAlignment = Alignment.CenterVertically,
            ) {
                BasicText(
                    stringResource(page.title), style = MaterialTheme.typography.labelLarge.copy(color = if (selected) Ink.night else Ink.paper, textAlign = TextAlign.Center),
                    maxLines = 1, overflow = TextOverflow.Ellipsis,
                    autoSize = TextAutoSize.StepBased(minFontSize = 11.sp, maxFontSize = 14.sp, stepSize = 0.5.sp),
                )
            }
        }
    }
}

private fun description(res: Resources, catalog: Catalog, t: Tuning): String = buildList {
    add(Words.mix(res, catalog, t))
    if (t.bpm > 0) add("${t.bpm} BPM")
    if (t.mood >= 0) add(res.getString(MOODS[t.mood]).lowercase())
    for ((part, id) in t.band) {
        val style = catalog.style(id) ?: continue
        add(res.getString(part.title) + " – " + res.getString(style.title))
    }
}.joinToString(" · ")

@Composable
private fun Item(
    catalog: Catalog, title: String, t: Tuning, current: Boolean, onClick: () -> Unit,
    song: Boolean = false, time: String? = null, change: TuningChange? = null,
    actions: @Composable RowScope.() -> Unit = {},
) {
    val res = LocalResources.current
    val colors = t.mix.map { catalog.color(it.style) to it.weight }
    val label = stringResource(if (song) R.string.library_play_whole else R.string.library_apply)
    BoxWithConstraints(
        Modifier.fillMaxWidth().clip(RoundedCornerShape(14.dp)).background(if (current) Ink.raised else Color.Transparent)
            .clickable(role = Role.Button, onClickLabel = label, onClick = onClick).padding(horizontal = 6.dp, vertical = 6.dp),
    ) {
        // On a phone the three actions would leave barely a word of the title visible.
        val stack = song && maxWidth < 380.dp * LocalDensity.current.fontScale
        Column {
            Row(Modifier.fillMaxWidth().heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
                Strip(colors, Modifier.size(width = 6.dp, height = 40.dp))
                Column(Modifier.weight(1f).padding(horizontal = 12.dp)) {
                    if (!stack && time != null) Text(time, style = MaterialTheme.typography.labelMedium, color = Ink.quiet)
                    Text(title, style = MaterialTheme.typography.titleSmall, maxLines = 2, overflow = TextOverflow.Ellipsis)
                    Text(description(res, catalog, t), style = MaterialTheme.typography.bodySmall, color = Ink.quiet, maxLines = if (t.band.isEmpty()) 2 else 4, overflow = TextOverflow.Ellipsis)
                    if (change != null) {
                        val destination = stringResource(R.string.change_from_bar, change.bar + 1, description(res, catalog, change.tuning))
                        Text(destination, style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.primary, maxLines = if (change.tuning.band.isEmpty()) 2 else 4, overflow = TextOverflow.Ellipsis)
                    }
                }
                if (!stack) actions()
            }
            if (stack) {
                Row(Modifier.fillMaxWidth().padding(start = 18.dp), verticalAlignment = Alignment.CenterVertically) {
                    if (time != null) Text(time, Modifier.weight(1f), style = MaterialTheme.typography.labelLarge, color = Ink.quiet)
                    else Spacer(Modifier.weight(1f))
                    actions()
                }
            }
        }
    }
}
