package cz.garon.musicgenerator.model

import org.json.JSONObject

enum class MixPart(internal val id: String) {
    Drums("drums"), Bass("bass"), Backing("backing"), Lead("lead")
}

/** Listening controls are independent of the settings used to compose a piece. */
@ConsistentCopyVisibility
data class ListeningMix private constructor(
    private val levels: Map<MixPart, Int>,
    private val mutes: Set<MixPart>,
    val solo: MixPart?,
) {
    constructor() : this(MixPart.entries.associateWith { 100 }, emptySet(), null)

    fun level(part: MixPart): Int = levels.getValue(part)
    fun muted(part: MixPart): Boolean = part in mutes

    /** Solo auditions a silent part without moving its slider or losing its mute. */
    fun effective(part: MixPart): Int = when {
        solo == part -> level(part).takeUnless { it == 0 } ?: 100
        solo != null || muted(part) -> 0
        else -> level(part)
    }

    val silent get() = MixPart.entries.all { effective(it) == 0 }
    val changed get() = solo != null || mutes.isNotEmpty() || levels.values.any { it != 100 }

    fun withLevel(part: MixPart, percent: Int): ListeningMix {
        val value = percent.coerceIn(0, 150)
        // Dragging a solo to zero must not bring it back at full volume.
        return copy(
            levels = levels + (part to value),
            mutes = mutes - part,
            solo = if (solo == part && value == 0) null else solo,
        )
    }

    fun toggleMute(part: MixPart): ListeningMix {
        if (solo == part) return copy(mutes = mutes + part, solo = null)
        if (level(part) == 0) return withLevel(part, 100)
        return copy(mutes = if (muted(part)) mutes - part else mutes + part)
    }

    fun toggleSolo(part: MixPart): ListeningMix = copy(solo = if (solo == part) null else part)

    fun encode(): String = JSONObject().apply {
        for (part in MixPart.entries) {
            put(part.id, JSONObject().put("level", level(part)).put("muted", muted(part)))
        }
    }.toString()

    companion object {
        fun decode(raw: String?): ListeningMix {
            if (raw.isNullOrBlank()) return ListeningMix()
            val saved = runCatching { JSONObject(raw) }.getOrNull() ?: return ListeningMix()
            val levels = MixPart.entries.associateWith { part ->
                saved.optJSONObject(part.id)?.optString("level")?.toIntOrNull()?.takeIf { it in 0..150 } ?: 100
            }
            val mutes = MixPart.entries.filterTo(mutableSetOf()) { saved.optJSONObject(it.id)?.optBoolean("muted") == true }
            val mix = ListeningMix(levels, mutes, null)
            return if (mix.silent) ListeningMix() else mix
        }
    }
}
