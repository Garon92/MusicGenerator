package cz.garon.musicgenerator.ui

import androidx.compose.ui.graphics.Color
import cz.garon.musicgenerator.engine.Cast
import cz.garon.musicgenerator.engine.Style
import cz.garon.musicgenerator.model.Tuning

/** The genres that play together from left to right, as in the mix, each in a colour that differs from the others. */
internal class Crew private constructor(cast: Cast, order: List<Style>) : List<Pair<Style, Color>> by order.zip(apart(order.map { it.color })) {
    constructor(cast: Cast, t: Tuning) : this(cast, cast.inOrder(t))

    /** In the order of the numbers that the notes carry. */
    val players = cast.players

    /** Colours in that order. */
    val colors = players.map { player -> first { it.first == player }.second }

    operator fun contains(style: Style) = style in players

    /** Clockwise from the top: the first one is on the left and the last one on the right, like their signs. Those who wait are at the bottom. */
    fun around(waiting: List<Style> = emptyList()) = drop(1).reversed() + waiting.map { it to it.color } + first()
}
