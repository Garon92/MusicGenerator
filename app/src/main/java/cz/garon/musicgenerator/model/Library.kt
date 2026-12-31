package cz.garon.musicgenerator.model

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.nio.file.Files
import java.nio.file.StandardCopyOption

/** Settings saved under a name. */
data class Preset(val name: String, val tuning: Tuning, val at: Long = 0)

/** Settings applied at a bar boundary, counting from the start of this piece. */
data class TuningChange(val bar: Int, val tuning: Tuning)

/**
 * Original rules through 1.2, melodies in 1.3, drums in 1.6, forms in 1.7, arrangements in 1.10,
 * motifs in 1.11, dynamics in 1.12 and style blending in 1.13.
 * Style-specific playing and arrangement rules in 1.14.
 * Instrument-specific phrasing and articulation in 1.16.
 * Written scenes for the genres that sounded alike in 1.24.
 * One genre leads and another one visits it in 1.26.
 * The guest brings a band of its own and gets its share of the piece in 1.27.
 * People rap and sing in 1.28.
 * The band answers the singer and second voices join the chorus in 1.31.
 * Up to three genres play as one band, and people rap and sing over the others, in 1.32.
 * That band has one rhythm at a time and leaves room for the words in 1.33.
 * Every song of a genre has another line-up in 1.35.
 * The shares deal out the rhythm of a mix, and words come back as late as they can, in 1.37.
 */
const val CURRENT_GENERATION = 22

/** Since this version every note of a mix belongs to one of its genres. */
const val GUEST_GENERATION = 13

/** Since this version up to three of them play together all the time. Before it there were two, a leader and a guest. */
const val BAND_GENERATION = 19

/** The initial settings and the changes heard during the piece. */
data class Piece(
    val seed: Long,
    val key: Int,
    val valence: Float,
    val energy: Float,
    val tuning: Tuning,
    val at: Long = 0,
    val startMode: Int = 0, // 0 full intro, 1 first piece, 2 after skipping
    val startBpm: Double = 0.0,
    val changes: List<TuningChange> = emptyList(),
    val generation: Int = CURRENT_GENERATION,
) {
    val finalTuning: Tuning get() = changes.lastOrNull()?.tuning ?: tuning

    /** A replay can start in a different context, and older libraries lack the intro details. */
    fun sameVersion(other: Piece): Boolean =
        seed == other.seed && generation == other.generation && key == other.key && tuning == other.tuning && changes == other.changes
}

/** What the listener keeps in the phone: the last settings, own presets, favourites and what has played. */
class Library(
    private val file: File,
    private val scope: CoroutineScope,
    private val known: (String) -> Boolean = { true },
) {
    private val _tuning = MutableStateFlow(Tuning.EMPTY)
    private val _presets = MutableStateFlow(emptyList<Preset>())
    private val _favourites = MutableStateFlow(emptyList<Piece>())
    private val _history = MutableStateFlow(emptyList<Piece>())
    private val _skilled = MutableStateFlow(false)
    private val _voices = MutableStateFlow(true)
    val tuning: StateFlow<Tuning> = _tuning
    val presets: StateFlow<List<Preset>> = _presets
    val favourites: StateFlow<List<Piece>> = _favourites
    val history: StateFlow<List<Piece>> = _history

    /** The listener has already moved a share in the mix and needs no hint. */
    val skilled: StateFlow<Boolean> = _skilled

    /** The listener wants to hear people rap and sing. */
    val voices: StateFlow<Boolean> = _voices
    private var saving: Job? = null

    init {
        runCatching { read(JSONObject(file.readText())) }
    }

    fun set(t: Tuning) {
        _tuning.value = t
        save()
    }

    fun learned() {
        if (_skilled.value) return
        _skilled.value = true
        save()
    }

    fun sing(on: Boolean) {
        _voices.value = on
        save()
    }

    /** Two arrangements of the same mix should start with distinct names in the save dialog. */
    fun suggestPresetName(base: String): String {
        val used = _presets.value.mapTo(hashSetOf()) { it.name }
        val stem = base.trim().ifEmpty { "Mix" }
        var number = 1
        while (true) {
            val suffix = if (number == 1) "" else " ($number)"
            val name = stem.take(60 - suffix.length).dropLastWhile { it.isHighSurrogate() }.trimEnd() + suffix
            if (name !in used) return name
            number++
        }
    }

    fun savePreset(name: String, t: Tuning, at: Long) {
        _presets.value = listOf(Preset(name, t, at)) + _presets.value.filter { it.name != name }
        save()
    }

    fun delete(p: Preset) {
        _presets.value -= p
        save()
    }

    /** Puts back a deleted preset, at the place given by its age. */
    fun restore(p: Preset) {
        _presets.value = (_presets.value.filter { it.name != p.name } + p).sortedByDescending { it.at }
        save()
    }

    fun isFavourite(seed: Long) = _favourites.value.any { it.seed == seed }
    fun isFavourite(p: Piece) = _favourites.value.any { it.sameVersion(p) }

    /** Adds the piece or takes it away; true = it is a favourite now. */
    fun toggleFavourite(p: Piece): Boolean {
        val was = isFavourite(p)
        _favourites.value = if (was) _favourites.value.filterNot { it.sameVersion(p) } else listOf(p) + _favourites.value
        save()
        return !was
    }

    fun played(p: Piece) {
        _history.value = (listOf(p) + _history.value.filter { it.seed != p.seed }).take(HISTORY)
        save()
    }

    private fun save() {
        saving?.cancel()
        saving = scope.launch(Dispatchers.IO) {
            delay(400)
            write()
        }
    }

    /** Right now, e.g. when the app goes away. */
    @Synchronized
    fun write() {
        val o = JSONObject().put("version", 3).put("tuning", _tuning.value.toJson())
            .put("presets", JSONArray().also { a -> _presets.value.forEach { a.put(JSONObject().put("name", it.name).put("at", it.at).put("tuning", it.tuning.toJson())) } })
            .put("favourites", pieces(_favourites.value))
            .put("history", pieces(_history.value))
            .put("skilled", _skilled.value)
            .put("voices", _voices.value)
        runCatching {
            // A new file first, then the swap: half a file is never left behind.
            val new = File(file.path + ".new")
            new.writeText(o.toString())
            Files.move(new.toPath(), file.toPath(), StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE)
        }
    }

    private fun JSONObject.readTuning(): Tuning? {
        return Tuning.from(optJSONObject("tuning") ?: return null, known)
    }

    private fun read(o: JSONObject) {
        // The player may have been left silent. A song or a preset always has a genre.
        val silent = o.optJSONObject("tuning")?.optJSONArray("mix")?.length() == 0
        (if (silent) Tuning.EMPTY else o.readTuning())?.let { _tuning.value = it }
        _presets.value = o.optJSONArray("presets").objects().mapNotNull { p ->
            val t = p.readTuning() ?: return@mapNotNull null
            Preset(p.optString("name"), t, p.optLong("at"))
        }
        // Versions that once differed only by a discarded override now play identically.
        _favourites.value = pieces(o.optJSONArray("favourites")).distinctBy {
            it.copy(at = 0, startMode = 0, startBpm = 0.0, valence = 0f, energy = 0f)
        }
        _history.value = pieces(o.optJSONArray("history")).take(HISTORY)
        _skilled.value = o.optBoolean("skilled")
        _voices.value = o.optBoolean("voices", true)
    }

    private fun pieces(list: List<Piece>) = JSONArray().also { a ->
        list.forEach { p ->
            val item = JSONObject().put("seed", p.seed.toString()).put("key", p.key).put("valence", p.valence.toDouble())
                .put("energy", p.energy.toDouble()).put("at", p.at).put("tuning", p.tuning.toJson()).put("generation", p.generation)
            if (p.startMode != 0) item.put("startMode", p.startMode)
            if (p.startBpm > 0 && p.startBpm.isFinite()) item.put("startBpm", p.startBpm)
            if (p.changes.isNotEmpty()) {
                val changes = JSONArray()
                p.changes.forEach { change ->
                    changes.put(JSONObject().put("bar", change.bar).put("tuning", change.tuning.toJson()))
                }
                item.put("changes", changes)
            }
            a.put(item)
        }
    }

    private fun pieces(a: JSONArray?) = a.objects().mapNotNull { p ->
        val t = p.readTuning() ?: return@mapNotNull null
        val seed = p.optString("seed").toLongOrNull() ?: return@mapNotNull null
        fun trait(name: String) = p.optDouble(name, 0.5).toFloat().takeIf { it in 0f..1f } ?: 0.5f
        Piece(
            seed, p.optInt("key").coerceIn(0, 11), trait("valence"), trait("energy"), t, p.optLong("at"),
            startMode = p.optString("startMode").toIntOrNull()?.takeIf { it in 0..2 } ?: 0,
            startBpm = p.optDouble("startBpm", 0.0).takeIf { it in 20.0..400.0 } ?: 0.0,
            changes = changes(p.optJSONArray("changes")),
            generation = p.optString("generation").toIntOrNull()?.takeIf { it in 1..CURRENT_GENERATION } ?: 1,
        )
    }

    private fun changes(a: JSONArray?): List<TuningChange> {
        if (a == null) return emptyList()
        // A single setting per bar. If a bar occurs twice, keep its last valid setting.
        val byBar = sortedMapOf<Int, Tuning>()
        for (i in 0 until minOf(a.length(), MAX_BARS)) {
            val change = a.optJSONObject(i) ?: continue
            val bar = change.optString("bar").toIntOrNull()?.takeIf { it in 1..MAX_BARS } ?: continue
            val tuning = change.readTuning() ?: continue
            byBar[bar] = tuning
        }
        return byBar.map { (bar, tuning) -> TuningChange(bar, tuning) }
    }

    private fun JSONArray?.objects(): List<JSONObject> = if (this == null) emptyList() else (0 until length()).mapNotNull { optJSONObject(it) }

    companion object {
        private const val MAX_BARS = 4096
        const val HISTORY = 40
    }
}
