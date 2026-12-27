package cz.garon.musicgenerator.ui

import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.graphics.vector.addPathNodes
import androidx.compose.ui.unit.dp

/** Icons of the app, drawn with one pen. */
object Icons {
    private fun icon(name: String, line: String = "", fill: String = "") = ImageVector.Builder(name, 24.dp, 24.dp, 24f, 24f).apply {
        if (fill.isNotEmpty()) addPath(addPathNodes(fill), fill = SolidColor(Color.White))
        if (line.isNotEmpty()) addPath(addPathNodes(line), stroke = SolidColor(Color.White), strokeLineWidth = 1.8f, strokeLineCap = StrokeCap.Round, strokeLineJoin = StrokeJoin.Round)
    }.build()

    private fun dot(x: Float, y: Float, r: Float) = "M${x - r} ${y}a$r $r 0 1 0 ${2 * r} 0a$r $r 0 1 0 ${-2 * r} 0z"

    val Play = icon("play", fill = "M8 5.14v13.72a1 1 0 0 0 1.53.85l10.9-6.86a1 1 0 0 0 0-1.7L9.53 4.29A1 1 0 0 0 8 5.14z")
    val Pause = icon("pause", fill = "M7.2 4.5h2.3a1 1 0 0 1 1 1v13a1 1 0 0 1-1 1H7.2a1 1 0 0 1-1-1v-13a1 1 0 0 1 1-1zM14.5 4.5h2.3a1 1 0 0 1 1 1v13a1 1 0 0 1-1 1h-2.3a1 1 0 0 1-1-1v-13a1 1 0 0 1 1-1z")
    val Next = icon("next", fill = "M5 5.6v12.8a.9.9 0 0 0 1.4.75l9.2-6.4a.9.9 0 0 0 0-1.5L6.4 4.85A.9.9 0 0 0 5 5.6zM18.2 5a1 1 0 0 1 1 1v12a1 1 0 0 1-2 0V6a1 1 0 0 1 1-1z")
    val Previous = icon("previous", fill = "M19 5.6v12.8a.9.9 0 0 1-1.4.75l-9.2-6.4a.9.9 0 0 1 0-1.5l9.2-6.4a.9.9 0 0 1 1.4.75zM5.8 5a1 1 0 0 0-1 1v12a1 1 0 0 0 2 0V6a1 1 0 0 0-1-1z")
    val Dice = icon("dice", line = "M8 4h8a4 4 0 0 1 4 4v8a4 4 0 0 1-4 4H8a4 4 0 0 1-4-4V8a4 4 0 0 1 4-4z", fill = dot(8.6f, 8.6f, 1.25f) + dot(15.4f, 8.6f, 1.25f) + dot(12f, 12f, 1.25f) + dot(8.6f, 15.4f, 1.25f) + dot(15.4f, 15.4f, 1.25f))
    val Tune = icon("tune", line = "M4 7h8.6M17.4 7H20M4 12h2.6M11.4 12H20M4 17h8.6M17.4 17H20" + dot(15f, 7f, 2.2f) + dot(9f, 12f, 2.2f) + dot(15f, 17f, 2.2f))
    private const val HEART = "M12 20S4 15.2 4 9.6A4.4 4.4 0 0 1 12 7a4.4 4.4 0 0 1 8 2.6C20 15.2 12 20 12 20z"
    val Heart = icon("heart", line = HEART)
    val HeartFull = icon("heartFull", line = HEART, fill = HEART)
    val Moon = icon("moon", line = "M20 14.3A8.2 8.2 0 1 1 9.7 4a6.6 6.6 0 0 0 10.3 10.3z")
    val Library = icon("library", line = "M5 5v14M9.6 5v14M14 5.4l4.8 13.2")
    val Info = icon("info", line = "M12 11.2v5M12 7.7v.05" + dot(12f, 12f, 8.2f))
    val Plus = icon("plus", line = "M12 5.5v13M5.5 12h13")
    val Minus = icon("minus", line = "M5.5 12h13")
    val Close = icon("close", line = "M6.5 6.5l11 11M17.5 6.5l-11 11")
    val Check = icon("check", line = "M5 12.6l4.4 4.4L19 7.4")
    val Trash = icon("trash", line = "M5 7h14M10 7V4.8h4V7M7 7l.8 12.2h8.4L17 7")
    val Save = icon("save", line = "M12 4.5v10.5M7.6 11L12 15.4 16.4 11M5 19.5h14")
    val Refresh = icon("refresh", line = "M18.6 9.2A7.4 7.4 0 1 0 19.4 12.6M19 4.8v4.6h-4.6")
    val Down = icon("down", line = "M6 9.5l6 6 6-6")
    val Radio = icon("radio", line = "M5 5a10 10 0 0 0 0 14M8 8a5.7 5.7 0 0 0 0 8M16 8a5.7 5.7 0 0 1 0 8M19 5a10 10 0 0 1 0 14", fill = dot(12f, 12f, 2.25f))
    val Band = icon("band", line = "M3 10v4M7.5 6v12M12 3v18M16.5 8v8M21 10v4")
    val Piano = icon("piano", line = "M4 5h16a1 1 0 0 1 1 1v12a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1zM9 12v7M15 12v7", fill = "M7 5h4v8H7zM13 5h4v8h-4z")
    private const val SPEAKER = "M3 9h4l5-4v14l-5-4H3z"
    val Sound = icon("sound", line = SPEAKER + "M15.5 9a5 5 0 0 1 0 6M18.5 6a9 9 0 0 1 0 12")
    val Mute = icon("mute", line = SPEAKER + "M16 9.5l5 5M21 9.5l-5 5")
    val Map = icon("songMap", line = "M3 7l6-3 6 3 6-3v13l-6 3-6-3-6 3zM9 4v13M15 7v13")
    val Back = icon("back", line = "M20 12H4M11 5l-7 7 7 7")
    private const val LOCK = "M7 10h10q2 0 2 2v6q0 2-2 2H7q-2 0-2-2v-6q0-2 2-2zM12 14v2"
    val Locked = icon("locked", line = LOCK + "M8 10V7a4 4 0 1 1 8 0v3")
    val Unlocked = icon("unlocked", line = LOCK + "M8 10V7a4 4 0 1 1 8 0")
    val Out = icon("out", line = "M8 16L17 7M9.5 7H17v7.5")
}
