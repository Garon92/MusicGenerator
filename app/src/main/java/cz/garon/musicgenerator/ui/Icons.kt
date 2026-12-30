package cz.garon.musicgenerator.ui

import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.graphics.vector.addPathNodes
import androidx.compose.ui.unit.dp

/** Icons of the app, drawn with one pen. The web has the same ones (docs/index.html). */
object Icons {
    private class Stroke(val data: String, val width: Float = 1.9f, val fill: Boolean = false)

    private fun icon(name: String, vararg lines: Stroke) = ImageVector.Builder(name, 24.dp, 24.dp, 24f, 24f).apply {
        val ink = SolidColor(Color.White)
        for (line in lines) addPath(addPathNodes(line.data), fill = ink.takeIf { line.fill }, stroke = ink,
            strokeLineWidth = line.width, strokeLineCap = StrokeCap.Round, strokeLineJoin = StrokeJoin.Round)
    }.build()

    private fun icon(name: String, data: String) = icon(name, Stroke(data))

    val Play = icon("play", Stroke("M6.5 4.8Q6.5 3 8 3.9L20 11q1.6 1 0 2L8 20.1q-1.5.9-1.5-.9Z", fill = true))
    val Pause = icon("pause", Stroke("M8 5v14M16 5v14", 4f))
    val Next = icon("next", Stroke("M5 5.2q0-1.4 1.2-.6l9.8 6.6q1.2.8 0 1.6l-9.8 6.6Q5 20.2 5 18.8Z", fill = true), Stroke("M19 5v14", 3f))
    val Previous = icon("previous", Stroke("M19 5.2q0-1.4-1.2-.6l-9.8 6.6q-1.2.8 0 1.6l9.8 6.6Q19 20.2 19 18.8Z", fill = true), Stroke("M5 5v14", 3f))
    private const val HEART = "M12 20.5 4.1 13A5.6 5.6 0 0 1 12 5a5.6 5.6 0 0 1 7.9 8Z"
    val Heart = icon("heart", HEART)
    val HeartFull = icon("heartFull", Stroke(HEART, fill = true))
    val Library = icon("library", "M4 4v16M9 4v16M14 4l6 16")
    val Moon = icon("moon", "M20.6 14.6A9 9 0 1 1 9.4 3.4a7.2 7.2 0 0 0 11.2 11.2Z")
    val Info = icon("info", "M12 11.2v5.3M12 7.6v.05M3 12a9 9 0 1 0 18 0a9 9 0 1 0-18 0")
    val Search = icon("search", "M3.5 10.5a7 7 0 1 0 14 0a7 7 0 1 0-14 0M16 16l5 5")
    val Close = icon("close", "M6 6l12 12M18 6L6 18")
    val Plus = icon("plus", "M12 5v14M5 12h14")
    val Minus = icon("minus", "M5 12h14")
    val Onward = icon("onward", "M5 12h14m-6-6 6 6-6 6")
    val Save = icon("save", "M12 3v12m-5-5 5 5 5-5M4 16v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3")
    val Refresh = icon("refresh", "M19 8.6A8 8 0 1 0 20 12.6M19.6 4v5h-5")
    val Piano = icon("piano", "M5 4.5h14a2 2 0 0 1 2 2v11a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-11a2 2 0 0 1 2-2ZM9 13v6.5M15 13v6.5M7.5 4.5V13h3V4.5M13.5 4.5V13h3V4.5")
    val Map = icon("songMap", "M3 13v-2M7.5 17V7M12 20V4M16.5 16V8M21 13v-2")
    val Voice = icon("voice", "M9 6a3 3 0 0 1 6 0v5a3 3 0 0 1-6 0ZM5.5 11a6.5 6.5 0 0 0 13 0M12 17.5V21")
    val Silent = icon("silent", "M9 9v2a3 3 0 0 0 5 2.2M15 10V6a3 3 0 0 0-5.8-1M5.5 11a6.5 6.5 0 0 0 11 4.7M18.5 11a6.5 6.5 0 0 1-.4 2.3M12 17.5V21M4 3.5l16 17")
    val Back = icon("back", "M20 12H4M11 5l-7 7 7 7")
    val Out = icon("out", "M7 17 17 7M9 7h8v8")
}
