package cz.garon.musicgenerator.ui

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
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.TextAutoSize
import androidx.compose.foundation.text.input.rememberTextFieldState
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.saveable.Saver
import androidx.compose.runtime.setValue
import androidx.compose.runtime.snapshotFlow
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
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Cast
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Piece
import cz.garon.musicgenerator.model.Tuning
import cz.garon.musicgenerator.model.TuningChange
import java.time.LocalDate
import java.time.ZoneId
import java.time.format.DateTimeFormatter
import java.time.format.FormatStyle
import java.util.Date
import kotlinx.coroutines.flow.drop

private enum class LibraryTab(@param:StringRes val title: Int) {
    Favourites(R.string.tab_favourites), History(R.string.tab_history)
}

@Composable
internal fun LibraryBrowser(
    playback: Playback,
    onClose: () -> Unit,
    working: Pair<String, Int>?,
    onExport: (Piece) -> Unit,
) {
    // These states outlive the list while a map is open.
    var tab by rememberSaveable { mutableStateOf(LibraryTab.Favourites) }
    val favouriteQuery = rememberTextFieldState()
    val historyQuery = rememberTextFieldState()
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

    val favourites by playback.library.favourites.collectAsStateWithLifecycle()
    val history by playback.library.history.collectAsStateWithLifecycle()
    val playing by playback.piece.collectAsStateWithLifecycle()
    val res = LocalResources.current
    val locale = res.configuration.locales[0]
    val recent = tab == LibraryTab.History
    val state = if (recent) historyList else favouriteList
    val field = if (recent) historyQuery else favouriteQuery
    val query = field.text.toString()
    val pieces = if (recent) history else favourites
    val catalog = playback.catalog
    val hits = remember(pieces, query, locale) {
        LibrarySearch(
            title = { Words.title(res, it) },
            style = { id -> catalog.style(id)?.let { res.getString(it.title) } ?: id },
            cast = { p -> playback.castOf(p)?.run { listOf(leader.id, guest.id) } },
        ).find(pieces, query)
    }
    val context = LocalContext.current
    val zone = ZoneId.systemDefault()
    val today = LocalDate.now(zone)
    val clock = remember(context, locale, zone) { DateFormat.getTimeFormat(context) }
    val date = remember(locale) { DateTimeFormatter.ofLocalizedDate(FormatStyle.MEDIUM).withLocale(locale) }

    // Other words begin at the top. Coming back from a map keeps the place.
    LaunchedEffect(field, state) { snapshotFlow { field.text.toString() }.drop(1).collect { state.requestScrollToItem(0) } }

    fun LazyListScope.songs(group: List<LibraryHit>) {
        // History has at most one row per seed. Favourites can contain several versions.
        items(group, key = if (recent) ({ hit: LibraryHit -> hit.piece.seed }) else null) { hit ->
            val p = hit.piece
            val liked = !recent || favourites.any { it.sameVersion(p) }
            val cast = remember(p) { playback.castOf(p) }
            Item(
                catalog, Words.title(res, p), cast, p.tuning, playing?.sameVersion(p) == true,
                onClick = { playback.replay(p); onClose() },
                time = if (recent && p.at > 0) clock.format(Date(p.at)) else null,
                // With a leader and a guest the shares say who leads the pieces after this one.
                change = if (cast == null) hit.change ?: p.changes.lastOrNull() else null,
            ) {
                RoundButton(Icons.Map, stringResource(R.string.open_map), { map = hit }, size = 48.dp)
                RoundButton(Icons.Save, stringResource(R.string.export), { onExport(p) }, size = 48.dp, tint = Ink.quiet)
                RoundButton(
                    if (liked) Icons.HeartFull else Icons.Heart,
                    stringResource(if (liked) R.string.favourite_remove else R.string.favourite_add),
                    { playback.library.toggleFavourite(p) }, size = 48.dp,
                    tint = if (liked) Ink.love else Ink.quiet,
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
                if (availableHeight >= 156.dp) {
                    LibraryTabs(tab) {
                        focus.clearFocus()
                        tab = it
                    }
                }
                if (pieces.isNotEmpty()) Search(field, stringResource(R.string.library_search), Modifier.padding(top = 10.dp, bottom = 6.dp))
                working?.let { (name, percent) -> Hint(stringResource(R.string.exporting, name, percent)) }
                key(tab) {
                    LazyColumn(
                        Modifier.fillMaxWidth().weight(1f), state = state,
                        contentPadding = PaddingValues(top = 6.dp, bottom = 24.dp),
                    ) {
                        when {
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

@Composable
private fun Item(
    catalog: Catalog, title: String, cast: Cast?, t: Tuning, current: Boolean, onClick: () -> Unit,
    time: String?, change: TuningChange?, actions: @Composable RowScope.() -> Unit,
) {
    val res = LocalResources.current
    val label = stringResource(R.string.library_play_whole)
    BoxWithConstraints(
        Modifier.fillMaxWidth().clip(RoundedCornerShape(14.dp)).background(if (current) Ink.raised else Color.Transparent)
            .clickable(role = Role.Button, onClickLabel = label, onClick = onClick).padding(horizontal = 6.dp, vertical = 6.dp),
    ) {
        // On a phone the three actions would leave barely a word of the title visible.
        val stack = maxWidth < 380.dp * LocalDensity.current.fontScale
        Column {
            Row(Modifier.fillMaxWidth().heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) {
                Lights(cast?.run { listOf(leader, guest) } ?: t.mix.sortedByDescending { it.weight }.take(3).mapNotNull { catalog.style(it.style) })
                Column(Modifier.weight(1f).padding(horizontal = 12.dp)) {
                    if (!stack && time != null) Text(time, style = MaterialTheme.typography.labelMedium, color = Ink.quiet)
                    Text(title, style = MaterialTheme.typography.titleSmall, maxLines = 2, overflow = TextOverflow.Ellipsis)
                    Text(Words.band(res, catalog, cast, t), style = MaterialTheme.typography.bodySmall, color = Ink.quiet, maxLines = 2, overflow = TextOverflow.Ellipsis)
                    if (change != null) {
                        val destination = stringResource(R.string.change_from_bar, change.bar + 1, Words.tiedMix(res, catalog, change.tuning))
                        Text(destination, style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.primary, maxLines = 2, overflow = TextOverflow.Ellipsis)
                    }
                }
                if (!stack) actions()
            }
            if (stack) {
                Row(Modifier.fillMaxWidth().padding(start = 54.dp), verticalAlignment = Alignment.CenterVertically) {
                    if (time != null) Text(time, Modifier.weight(1f), style = MaterialTheme.typography.labelLarge, color = Ink.quiet)
                    else Spacer(Modifier.weight(1f))
                    actions()
                }
            }
        }
    }
}
