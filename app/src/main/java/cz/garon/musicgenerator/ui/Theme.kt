package cz.garon.musicgenerator.ui

import androidx.compose.material3.LocalContentColor
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.ExperimentalTextApi
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.Font
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontVariation
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp
import cz.garon.musicgenerator.R

/** The same colours as on the web (docs/player/ui.css). */
object Ink {
    val night = Color(0xFF0B0C14)
    val bar = Color(0xFF11121B)
    val sheet = Color(0xFF13141E)
    val raised = Color(0xFF1B1D29)
    val rail = Color(0xFF323446)
    val line = Color(0x14FFFFFF)
    val paper = Color(0xFFF7F5F2)
    val quiet = Color(0xFFA5A6B8)
    val faint = Color(0xFF8D8EA1)
    val love = Color(0xFFFF51AB)

    /** Stands for the leading genre while none is chosen. */
    val unlit = Color(0xFF8A8CA3)
}

@OptIn(ExperimentalTextApi::class)
private fun variable(id: Int, vararg weights: Int) = FontFamily(
    weights.map { Font(id, FontWeight(it), variationSettings = FontVariation.Settings(FontVariation.weight(it))) },
)

/** Names of styles and pieces. */
val Loud = variable(R.font.unbounded, 400, 500, 600, 700)

/** Everything else. */
val Plain = variable(R.font.manrope, 400, 500, 600, 700, 800)

private val type = Typography().run {
    fun TextStyle.plain(weight: Int = 500) = copy(fontFamily = Plain, fontWeight = FontWeight(weight), letterSpacing = 0.sp)
    copy(
        titleLarge = titleLarge.copy(fontFamily = Loud, fontWeight = FontWeight.Medium, fontSize = 20.sp, letterSpacing = 0.sp),
        titleMedium = titleMedium.copy(fontFamily = Loud, fontWeight = FontWeight.Medium, fontSize = 15.sp, letterSpacing = 0.sp),
        titleSmall = titleSmall.plain(700),
        bodyLarge = bodyLarge.plain(),
        bodyMedium = bodyMedium.plain(),
        bodySmall = bodySmall.plain(),
        labelLarge = labelLarge.plain(700),
        labelMedium = labelMedium.plain(600),
        labelSmall = labelSmall.plain(600),
    )
}

@Composable
fun MusicTheme(accent: Color = Ink.paper, content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = darkColorScheme(
            primary = accent,
            onPrimary = Ink.night,
            secondary = accent,
            onSecondary = Ink.night,
            background = Ink.night,
            onBackground = Ink.paper,
            surface = Ink.night,
            onSurface = Ink.paper,
            onSurfaceVariant = Ink.quiet,
            surfaceVariant = Ink.raised,
            surfaceContainer = Ink.sheet,
            surfaceContainerLow = Ink.sheet,
            surfaceContainerHigh = Ink.raised,
            surfaceContainerHighest = Ink.raised,
            outline = Ink.faint,
            outlineVariant = Ink.line,
        ),
        typography = type,
    ) { CompositionLocalProvider(LocalContentColor provides Ink.paper, content = content) }
}
