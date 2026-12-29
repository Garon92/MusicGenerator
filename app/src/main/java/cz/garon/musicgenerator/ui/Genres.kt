package cz.garon.musicgenerator.ui

import androidx.annotation.StringRes
import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.keyframes
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.IntrinsicSize
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyGridItemScope
import androidx.compose.foundation.lazy.grid.LazyGridScope
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.shape.CircleShape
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
import androidx.compose.material3.ripple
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
import androidx.compose.ui.draw.dropShadow
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.graphics.shadow.Shadow
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.onClick
import androidx.compose.ui.semantics.role
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.rememberTextMeasurer
import androidx.compose.ui.text.style.Hyphens
import androidx.compose.ui.text.style.LineBreak
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import cz.garon.musicgenerator.R
import cz.garon.musicgenerator.engine.Catalog
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.Preset
import cz.garon.musicgenerator.model.Tuning

/** One of the twelve groups in the picker. The first one holds the moods, the other ones go through the rainbow. */
internal class Shelf(@param:StringRes val title: Int, @param:StringRes val short: Int, val sign: String, val color: Color, val styles: List<Style>)

internal fun shelves(catalog: Catalog) = listOf(Shelf(R.string.moods, R.string.moods, "", Ink.paper, emptyList())) +
    catalog.groups.map { (family, styles) -> Shelf(family.title, family.short, family.sign, catalog.color(family.sign), styles) }

/** A mix to start with, a ready one or [own]. */
internal class Mood(val name: String, val tuning: Tuning, val own: Preset? = null) {
    val key get() = if (own == null) "mood $name" else "own $name"
}

/** What is on offer: the open shelf, or whatever fits the words in the search field. */
internal class Offer(val catalog: Catalog, val shelves: List<Shelf>, val open: Int, val own: List<Mood>, val ready: List<Mood>, query: String, title: (Int) -> String) {
    private val text = query.searchable().replace(" ", "")
    val searching = text.isNotEmpty()
    val shelf = shelves[open]
    val next = shelves[(open + 1) % shelves.size]

    private fun String.fits() = searchable().replace(" ", "").contains(text)
    val moods = if (searching) (own + ready).filter { it.name.fits() } else emptyList()

    /** Names that begin with the words come first, the rest of a group with such a name last. */
    val styles = if (!searching) emptyList() else shelves.flatMap { shelf ->
        val all = title(shelf.title).fits()
        shelf.styles.mapNotNull { style ->
            val name = title(style.title)
            val rank = if (name.searchable().replace(" ", "").startsWith(text)) 0 else if (name.fits() || style.id.contains(text)) 1 else if (all) 2 else 3
            (rank to style).takeIf { rank < 3 }
        }
    }.sortedBy { it.first }.map { it.second }
}

/** What a tap in the picker does. */
internal class Choice(val toggle: (Style) -> Unit, val play: (Mood) -> Unit, val forget: (Preset) -> Unit, val onward: () -> Unit)

internal fun LazyGridScope.whole(key: String, content: @Composable LazyGridItemScope.() -> Unit) = item(key, { GridItemSpan(maxLineSpan) }, content = content)

internal fun LazyGridScope.picker(offer: Offer, tuning: Tuning, choice: Choice) {
    fun title(key: String, @StringRes text: Int, color: Color) = whole("title $key") {
        Text(
            stringResource(text), Modifier.padding(top = 10.dp, bottom = 2.dp).semantics { heading() },
            color = lerp(color, Color.White, 0.3f), fontFamily = Loud, fontWeight = FontWeight.Medium, fontSize = 14.sp,
        )
    }

    fun moods(key: String, @StringRes text: Int, moods: List<Mood>) {
        if (moods.isEmpty()) return
        title(key, text, Ink.paper)
        whole(key) { Moods(offer.catalog, moods, tuning, choice) }
    }

    fun tiles(key: String, styles: List<Style>) = items(styles, { "$key ${it.id}" }, contentType = { "tile" }) { style ->
        Tile(style, tuning.has(style.id), tuning.mix.size >= Tuning.MAX_STYLES) { choice.toggle(style) }
    }
    when {
        offer.searching -> {
            moods("found moods", R.string.moods, offer.moods)
            if (offer.styles.isNotEmpty()) {
                title("found", R.string.genres, Ink.paper)
                tiles("found", offer.styles)
            } else if (offer.moods.isEmpty()) whole("none") {
                Text(stringResource(R.string.styles_none), Modifier.padding(vertical = 26.dp), color = Ink.quiet, style = MaterialTheme.typography.bodyMedium, textAlign = TextAlign.Center)
            }
        }
        offer.open == 0 -> {
            moods("own", R.string.mine, offer.own)
            moods("ready", R.string.moods, offer.ready)
            title("top", R.string.popular, Ink.paper)
            tiles("top", offer.catalog.featured)
        }
        else -> {
            title("shelf", offer.shelf.title, offer.shelf.color)
            tiles("shelf", offer.shelf.styles)
            whole("onward") { Onward(offer.next, choice.onward) }
        }
    }
}

/** A tube catches light like a real one: it flickers first. */
@Composable
private fun Modifier.strike(on: Boolean): Modifier {
    val light = remember { Animatable(1f) }
    var before by remember { mutableStateOf(on) }
    LaunchedEffect(on) {
        if (on && !before) light.animateTo(1f, keyframes {
            durationMillis = 480
            0.25f at 0
            1f at 45
            0.25f at 90
            1f at 145
            0.25f at 210
        })
        before = on
    }
    return graphicsLayer { alpha = light.value }
}

@Composable
private fun Tile(style: Style, on: Boolean, full: Boolean, onToggle: () -> Unit) {
    val shape = RoundedCornerShape(18.dp)
    val c = style.color
    // Room for two lines everywhere, so that all tiles in a row are equally high.
    val least = 65.dp + with(LocalDensity.current) { 11.5.sp.toDp() } * 2.6f
    Column(
        Modifier.fillMaxWidth().heightIn(min = least).alpha(if (full && !on) 0.5f else 1f)
            .then(if (on) Modifier.dropShadow(shape, Shadow(20.dp, c, alpha = 0.34f)).clip(shape).background(Ink.night) else Modifier.clip(shape))
            .background(Brush.linearGradient(if (on) listOf(c.copy(alpha = 0.3f), c.copy(alpha = 0.22f)) else listOf(c.copy(alpha = 0.14f), c.copy(alpha = 0.05f))))
            .border(1.dp, if (on) c else c.copy(alpha = 0.18f), shape)
            .toggleable(on, role = Role.Checkbox) { onToggle() }
            .padding(start = 4.dp, top = 13.dp, end = 4.dp, bottom = 9.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Sign(style.id, c, Modifier.size(35.dp).strike(on), lit = on)
        Spacer(Modifier.height(8.dp))
        Label(stringResource(style.title), if (on) Color.White else Color(0xFFDCDCE6))
    }
}

/** A word is never divided: one wider than the tile gets smaller letters. Only very large system letters need a hyphen. */
@Composable
private fun Label(text: String, color: Color, modifier: Modifier = Modifier, size: Float = 11.5f, lines: Int = 3) = BoxWithConstraints(modifier) {
    // Android does not break a line after a hyphen by itself.
    val name = if (text.length > 12) text.replace("-", "-\u200B") else text
    val style = TextStyle(
        color = color, fontFamily = Plain, fontWeight = FontWeight.Bold, fontSize = size.sp, lineHeight = (size * 1.22f).sp,
        textAlign = TextAlign.Center, lineBreak = LineBreak.Heading,
    )
    val letters = rememberTextMeasurer(1)
    val room = constraints.maxWidth - 2
    val words = remember(name, letters) { name.split(' ', '\u200B') }
    val widest = remember(words, letters) { words.maxOf { letters.measure(it, style, softWrap = false, maxLines = 1).size.width } }
    val fits = remember(words, letters, room) { if (widest <= room) 1f else words.minOf { letters.fit(it, style, room, 0.8f) } }
    // Two short words look better below each other than squeezed between the edges.
    val air = with(LocalDensity.current) { ((room - widest) / 2f).toDp() }.coerceIn(0.dp, 4.dp)
    BasicText(
        name, Modifier.padding(horizontal = air), maxLines = lines, overflow = TextOverflow.Ellipsis,
        style = style.copy(fontSize = style.fontSize * fits.coerceAtLeast(0.8f), hyphens = if (fits < 0.8f) Hyphens.Auto else Hyphens.None),
    )
}

@Composable
private fun Moods(catalog: Catalog, moods: List<Mood>, tuning: Tuning, choice: Choice) = BoxWithConstraints {
    val across = ((maxWidth + 8.dp) / 112.dp).toInt().coerceAtLeast(2)
    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
        for (row in moods.chunked(across)) Row(Modifier.fillMaxWidth().height(IntrinsicSize.Min), Arrangement.spacedBy(8.dp)) {
            for (mood in row) Card(catalog, mood, mood.tuning == tuning, choice, Modifier.weight(1f).fillMaxHeight())
            if (row.size < across) Spacer(Modifier.weight((across - row.size).toFloat()).padding(start = 8.dp * (across - row.size - 1)))
        }
    }
}

@Composable
private fun Card(catalog: Catalog, mood: Mood, on: Boolean, choice: Choice, modifier: Modifier) {
    val shape = RoundedCornerShape(18.dp)
    val ids = mood.tuning.mix.map { it.style }
    val first = catalog.color(ids.first())
    val last = catalog.color(ids.last())
    Box(modifier) {
        Column(
            Modifier.fillMaxWidth().fillMaxHeight().heightIn(min = 80.dp)
                .then(if (on) Modifier.dropShadow(shape, Shadow(18.dp, first, alpha = 0.4f)).clip(shape).background(Ink.night) else Modifier.clip(shape))
                .background(Brush.linearGradient(listOf(first.copy(alpha = 0.25f), last.copy(alpha = 0.13f))))
                .border(1.dp, if (on) Color.White else first.copy(alpha = 0.24f), shape)
                .selectable(on, role = Role.Button) { choice.play(mood) }
                // The cross of a saved mix needs its corner.
                .padding(start = 6.dp, top = if (mood.own == null) 12.dp else 17.dp, end = 6.dp, bottom = if (mood.own == null) 12.dp else 9.dp),
            Arrangement.spacedBy(9.dp, Alignment.CenterVertically), Alignment.CenterHorizontally,
        ) {
            val small = ids.size > 3
            Row(Modifier.height(24.dp), Arrangement.spacedBy(if (small) 3.dp else 5.dp), Alignment.CenterVertically) {
                for (id in ids) Sign(id, catalog.color(id), Modifier.size(if (small) 16.dp else 24.dp), lit = true)
            }
            BasicText(
                mood.name, maxLines = 2, overflow = TextOverflow.Ellipsis,
                style = TextStyle(Ink.paper, 12.5.sp, FontWeight.Bold, fontFamily = Plain, textAlign = TextAlign.Center, lineHeight = 15.sp, lineBreak = LineBreak.Heading),
            )
        }
        if (mood.own != null) {
            val label = stringResource(R.string.forget, mood.name)
            Box(
                Modifier.align(Alignment.TopEnd).offset(9.dp, (-11).dp).size(40.dp).clip(CircleShape).clickable(role = Role.Button, onClickLabel = label) { choice.forget(mood.own) }.semantics { contentDescription = label },
                contentAlignment = Alignment.Center,
            ) { Box(Modifier.size(20.dp).background(Color(0xFF3A3C50), CircleShape), contentAlignment = Alignment.Center) { Icon(Icons.Close, null, Modifier.size(11.dp)) } }
        }
    }
}

/** All the groups in sight, round so that nobody takes them for genres. A dot marks those that are in the mix. */
@Composable
internal fun Groups(shelves: List<Shelf>, open: Int, tuning: Tuning, low: Boolean, onOpen: (Int) -> Unit) = BoxWithConstraints(Modifier.padding(top = 4.dp)) {
    // On a low screen two rows leave room for the genres below them.
    val across = if (maxWidth > if (low) 300.dp else 480.dp) 6 else 4
    val size = if (low) 38.dp else 42.dp
    Column(Modifier.selectableGroup(), Arrangement.spacedBy(if (low) 4.dp else 9.dp)) {
        for (row in shelves.indices.chunked(across)) Row(Modifier.fillMaxWidth()) {
            for (i in row) {
                val shelf = shelves[i]
                val on = i == open
                Column(
                    // Not clipped, or the glow of the open group would end at an edge.
                    Modifier.weight(1f).selectable(on, remember { MutableInteractionSource() }, ripple(bounded = false, radius = 42.dp), role = Role.Tab) { onOpen(i) },
                    Arrangement.spacedBy(5.dp), Alignment.CenterHorizontally,
                ) {
                    Box(Modifier.padding(top = 3.dp)) {
                        Box(
                            Modifier.size(size).then(if (on) Modifier.dropShadow(CircleShape, Shadow(18.dp, shelf.color, alpha = 0.4f)).background(Ink.night, CircleShape) else Modifier)
                                .background(shelf.color.copy(alpha = if (on) 0.24f else 0.11f), CircleShape)
                                .border(1.5.dp, if (on) shelf.color else shelf.color.copy(alpha = 0.34f), CircleShape),
                            contentAlignment = Alignment.Center,
                        ) { Sign(shelf.sign, shelf.color, Modifier.size(size * 0.59f), lit = on) }
                        if (shelf.styles.any { tuning.has(it.id) }) Box(
                            Modifier.align(Alignment.TopEnd).offset(1.5.dp, (-1.5).dp).size(15.dp).background(Ink.night, CircleShape).padding(2.5.dp).background(Color.White, CircleShape),
                        )
                    }
                    Label(stringResource(shelf.short), if (on) Ink.paper else Ink.quiet, Modifier.padding(bottom = 3.dp), if (low) 10f else 11.5f, lines = 2)
                }
            }
            if (row.size < across) Spacer(Modifier.weight((across - row.size).toFloat()))
        }
    }
}

/** The end of a shelf leads to the next one, so that nobody has to go back up. */
@Composable
private fun Onward(shelf: Shelf, onClick: () -> Unit) {
    val shape = RoundedCornerShape(18.dp)
    val label = stringResource(R.string.onward, stringResource(shelf.title))
    Row(
        Modifier.padding(top = 6.dp).fillMaxWidth().heightIn(min = 52.dp).clip(shape).background(shelf.color.copy(alpha = 0.09f)).border(1.dp, shelf.color.copy(alpha = 0.26f), shape)
            .clickable(role = Role.Button, onClick = onClick).clearAndSetSemantics { contentDescription = label; role = Role.Button; onClick { onClick(); true } }.padding(horizontal = 14.dp),
        Arrangement.Center, Alignment.CenterVertically,
    ) {
        Sign(shelf.sign, shelf.color, Modifier.size(24.dp))
        Text(stringResource(shelf.title), Modifier.padding(horizontal = 10.dp), style = MaterialTheme.typography.titleSmall)
        Icon(Icons.Onward, null, Modifier.size(20.dp))
    }
}

@Composable
internal fun Search(query: TextFieldState, hint: String, modifier: Modifier = Modifier, touch: MutableInteractionSource? = null) {
    val focus = LocalFocusManager.current
    val shape = RoundedCornerShape(15.dp)
    BasicTextField(
        query, modifier.fillMaxWidth().semantics { contentDescription = hint }, lineLimits = TextFieldLineLimits.SingleLine,
        textStyle = MaterialTheme.typography.bodyLarge.copy(color = Ink.paper), cursorBrush = SolidColor(MaterialTheme.colorScheme.primary),
        keyboardOptions = KeyboardOptions(imeAction = ImeAction.Search), onKeyboardAction = { focus.clearFocus() }, interactionSource = touch,
        decorator = { field ->
            Row(
                Modifier.height(48.dp).clip(shape).background(Ink.raised).border(1.dp, Ink.line, shape).padding(start = 15.dp),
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
}

/** The signs of a piece, the leading one bigger. */
@Composable
internal fun Lights(styles: List<Style>, modifier: Modifier = Modifier) {
    Column(modifier.width(42.dp), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(3.dp)) {
        styles.firstOrNull()?.let { Sign(it.id, it.color, Modifier.size(26.dp), lit = true) }
        if (styles.size > 1) Row(horizontalArrangement = Arrangement.spacedBy(3.dp)) {
            for (style in styles.drop(1)) Sign(style.id, style.color, Modifier.size(19.dp), lit = true)
        }
    }
}
