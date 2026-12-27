package cz.garon.musicgenerator.ui

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.ExperimentalTextApi
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.Font
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontVariation
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp
import cz.garon.musicgenerator.R

object Ink {
    val night = Color(0xFF0B0C12)
    val sheet = Color(0xFF14161F)
    val raised = Color(0xFF1F222E)
    val line = Color(0x24FFFFFF)
    val paper = Color(0xFFF5F2EB)
    val quiet = Color(0xFFB4B4C2)
    val faint = Color(0xFF8A8B9C)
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
        content = content,
    )
}
