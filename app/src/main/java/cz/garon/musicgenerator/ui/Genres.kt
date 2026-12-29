package cz.garon.musicgenerator.ui

import androidx.annotation.StringRes
import androidx.compose.foundation.ScrollState
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyGridScope
import androidx.compose.foundation.lazy.grid.LazyGridState
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.text.input.TextFieldLineLimits
import androidx.compose.foundation.text.input.TextFieldState
import androidx.compose.foundation.text.input.clearText
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.draw.dropShadow
import androidx.compose.ui.graphics.BlendMode
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.CompositingStrategy
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.graphics.shadow.Shadow
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.style.Hyphens
import androidx.compose.ui.text.style.LineBreak
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.Tuning

/** The most played genres, or a family. All the shelves together go through the rainbow. */
internal class Shelf(val name: String, @param:StringRes val title: Int, val sign: String, val color: Color, val styles: List<Style>) {
    fun key(style: Style) = "$name ${style.id}"
}

internal fun shelves(catalog: Catalog) = listOf(Shelf("top", R.string.popular, "", Ink.paper, catalog.featured)) +
    catalog.groups.map { (family, styles) -> Shelf(family.name, family.title, family.sign, catalog.color(family.sign), styles) }

/** The shelves with the genres that match. The most played ones would only repeat them. */
internal fun List<Shelf>.matching(query: String, title: (Int) -> String): List<Shelf> {
    val text = query.searchable().replace(" ", "")
    if (text.isEmpty()) return this
    fun String.fits() = searchable().replace(" ", "").contains(text)
    return drop(1).mapNotNull { shelf ->
        val found = if (title(shelf.title).fits()) shelf.styles else shelf.styles.filter { title(it.title).fits() || it.id.contains(text) }
        if (found.isEmpty()) null else Shelf(shelf.name, shelf.title, shelf.sign, shelf.color, found)
    }
}

/** The shelf that is being read. */
internal fun LazyGridState.shelf(): String? = layoutInfo.run {
    val line = viewportSize.height * 2 / 5
    visibleItemsInfo.lastOrNull { it.contentType != null && it.offset.y <= line }?.key?.toString()?.substringBefore(' ')
}

internal fun LazyGridScope.tiles(shelves: List<Shelf>, tuning: Tuning, onToggle: (Shelf, Style) -> Unit) {
    val full = tuning.mix.size >= Tuning.MAX_STYLES
    for (shelf in shelves) {
        item(shelf.name, { GridItemSpan(maxLineSpan) }, "title") {
            Text(
                stringResource(shelf.title), Modifier.padding(top = 12.dp, bottom = 2.dp).semantics { heading() },
                color = lerp(shelf.color, Color.White, 0.3f), fontFamily = Loud, fontWeight = FontWeight.Medium, fontSize = 13.sp,
            )
        }
        items(shelf.styles, shelf::key, contentType = { "tile" }) { style ->
            Tile(style, tuning.has(style.id), full) { onToggle(shelf, style) }
        }
    }
    if (shelves.isEmpty()) item("none", { GridItemSpan(maxLineSpan) }) {
        Text(stringResource(R.string.styles_none), Modifier.padding(vertical = 26.dp), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium, textAlign = TextAlign.Center)
    }
}

@Composable
private fun Tile(style: Style, on: Boolean, full: Boolean, onToggle: () -> Unit) {
    val shape = RoundedCornerShape(18.dp)
    Column(
        Modifier.fillMaxWidth().heightIn(min = 88.dp).alpha(if (full && !on) 0.45f else 1f)
            .then(if (on) Modifier.dropShadow(shape, Shadow(18.dp, style.color, alpha = 0.26f)) else Modifier)
            .clip(shape)
            .then(if (on) Modifier.background(Ink.night).background(style.color.copy(alpha = 0.17f)).border(1.dp, style.color, shape) else Modifier.background(Color.White.copy(alpha = 0.03f)))
            .toggleable(on, role = Role.Checkbox) { onToggle() }
            .padding(start = 4.dp, top = 13.dp, end = 4.dp, bottom = 9.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Sign(style.id, style.color, Modifier.size(35.dp), lit = on)
        Spacer(Modifier.height(8.dp))
        BasicText(
            stringResource(style.title),
            style = TextStyle(
                color = if (on) Color.White else Color(0xFFCFCFDB), fontFamily = Plain, fontWeight = FontWeight.Bold, fontSize = 11.5.sp, lineHeight = 14.sp,
                textAlign = TextAlign.Center, lineBreak = LineBreak.Heading, hyphens = Hyphens.Auto,
            ),
            maxLines = 3, overflow = TextOverflow.Ellipsis,
        )
    }
}

/** Search and the signs of the families, which jump to their shelves. */
@Composable
internal fun Find(query: TextFieldState, count: Int, shelves: List<Shelf>, here: String?, onJump: (Shelf) -> Unit, modifier: Modifier = Modifier) {
    val focus = LocalFocusManager.current
    Column(modifier) {
        val hint = stringResource(R.string.styles_search, count)
        BasicTextField(
            query, Modifier.fillMaxWidth().semantics { contentDescription = hint }, lineLimits = TextFieldLineLimits.SingleLine,
            textStyle = MaterialTheme.typography.bodyLarge.copy(color = Ink.paper), cursorBrush = SolidColor(MaterialTheme.colorScheme.primary),
            keyboardOptions = KeyboardOptions(imeAction = ImeAction.Search), onKeyboardAction = { focus.clearFocus() },
            decorator = { field ->
                Row(
                    Modifier.height(48.dp).clip(RoundedCornerShape(15.dp)).background(Ink.raised).border(1.dp, Ink.line, RoundedCornerShape(15.dp)).padding(start = 15.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    Icon(Icons.Search, null, Modifier.size(19.dp), tint = Ink.quiet)
                    Box(Modifier.weight(1f).padding(horizontal = 11.dp)) {
                        if (query.text.isEmpty()) Text(hint, color = Ink.quiet, style = MaterialTheme.typography.bodyLarge, maxLines = 1, overflow = TextOverflow.Ellipsis)
                        field()
                    }
                    if (query.text.isNotEmpty()) RoundButton(Icons.Close, stringResource(R.string.library_clear), { query.clearText() }, tint = Ink.quiet, picture = 17.dp)
                }
            },
        )
        val rail = rememberScrollState()
        Rail(shelves, here, rail, onJump)
    }
}

@Composable
private fun Rail(shelves: List<Shelf>, here: String?, rail: ScrollState, onJump: (Shelf) -> Unit) {
    val step = with(LocalDensity.current) { 42.dp.toPx() }
    LaunchedEffect(here) {
        val at = shelves.indexOfFirst { it.name == here }
        if (at >= 0) rail.animateScrollTo(((at + 0.5f) * step - rail.viewportSize / 2).toInt().coerceAtLeast(0))
    }
    Row(
        // The signs fade out where more of them follow.
        Modifier.padding(top = 9.dp).fillMaxWidth().graphicsLayer { compositingStrategy = CompositingStrategy.Offscreen }
            .drawWithContent {
                drawContent()
                val from = size.width - 36.dp.toPx()
                drawRect(Brush.horizontalGradient(listOf(Color.Black, Color.Transparent), from, size.width), blendMode = BlendMode.DstIn)
            }
            .horizontalScroll(rail).padding(end = 30.dp),
    ) {
        for (shelf in shelves) {
            val name = stringResource(shelf.title)
            Box(
                Modifier.padding(horizontal = 1.dp).size(40.dp).clip(RoundedCornerShape(13.dp))
                    .background(if (shelf.name == here) shelf.color.copy(alpha = 0.2f) else Color.Transparent)
                    .clickable(role = Role.Button, onClickLabel = name) { onJump(shelf) }.semantics { contentDescription = name },
                contentAlignment = Alignment.Center,
            ) { Sign(shelf.sign, shelf.color, Modifier.size(24.dp)) }
        }
    }
}

@Composable
internal fun MixHeading(tuning: Tuning, onClear: () -> Unit, modifier: Modifier = Modifier) {
    Row(modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
        Text(stringResource(R.string.mix_title), Modifier.semantics { heading() }, style = MaterialTheme.typography.titleLarge)
        Text(stringResource(R.string.mix_count, tuning.mix.size, Tuning.MAX_STYLES), Modifier.padding(start = 12.dp).weight(1f), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium)
        Box(
            Modifier.heightIn(min = 44.dp).clip(RoundedCornerShape(22.dp)).clickable(role = Role.Button, onClick = onClear).padding(horizontal = 14.dp),
            contentAlignment = Alignment.Center,
        ) { Text(stringResource(R.string.clear), color = Ink.quiet, style = MaterialTheme.typography.labelLarge) }
    }
}

/** One lit genre. Its share can be dragged, the others keep their proportions. */
@Composable
internal fun MixRow(playback: Playback, tuning: Tuning, index: Int, modifier: Modifier = Modifier) {
    val share = tuning.mix[index]
    val style = playback.catalog.style(share.style) ?: return
    val name = stringResource(style.title)
    Row(modifier.fillMaxWidth().heightIn(min = 44.dp), verticalAlignment = Alignment.CenterVertically) {
        Sign(style.id, style.color, Modifier.size(28.dp), lit = true)
        val label = MaterialTheme.typography.titleSmall
        if (tuning.mix.size == 1) Text(name, Modifier.weight(1f).padding(start = 12.dp), style = label)
        else {
            val percent = "${tuning.percents()[index]} %"
            // The proportions at the start of the drag, so that nobody is lost at its end.
            var held by remember { mutableStateOf<Tuning?>(null) }
            val least = Tuning.MIN_SHARE
            val room = 1 - least * tuning.mix.size
            Text(name, Modifier.weight(0.9f).padding(start = 12.dp, end = 6.dp), style = label, maxLines = 2, overflow = TextOverflow.Ellipsis)
            Track(
                ((share.weight - least) / room).coerceIn(0f, 1f), name, percent, style.color,
                { v ->
                    val from = held ?: tuning.also { held = it }
                    playback.tune(from.withShare(style.id, least + v * room))
                },
                { held = null }, Modifier.weight(1f),
            )
            Text(percent, Modifier.width(48.dp), color = lerp(style.color, Color.White, 0.3f), style = MaterialTheme.typography.labelLarge, textAlign = TextAlign.End, maxLines = 1)
        }
        RoundButton(Icons.Close, stringResource(R.string.remove_style, name), { playback.toggleGenre(style.id) }, size = 44.dp, tint = Ink.quiet, picture = 17.dp)
    }
}

/** Up to three signs of a mix, the leading one bigger. */
@Composable
internal fun Lights(catalog: Catalog, tuning: Tuning, modifier: Modifier = Modifier) {
    val ids = tuning.mix.sortedByDescending { it.weight }.take(3).map { it.style }
    Column(modifier.width(42.dp), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(3.dp)) {
        Sign(ids.first(), catalog.color(ids.first()), Modifier.size(26.dp), lit = true)
        if (ids.size > 1) Row(horizontalArrangement = Arrangement.spacedBy(3.dp)) {
            for (id in ids.drop(1)) Sign(id, catalog.color(id), Modifier.size(19.dp), lit = true)
        }
    }
}
