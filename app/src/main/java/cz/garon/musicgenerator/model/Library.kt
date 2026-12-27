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

/** One piece of music: from the seed, the key and the settings the engine writes it again. */
data class Piece(val seed: Long, val key: Int, val valence: Float, val energy: Float, val tuning: Tuning, val at: Long = 0)

/** What the listener keeps in the phone: the last settings, own presets, favourites and what has played. */
class Library(private val file: File, private val scope: CoroutineScope, private val known: (String) -> Boolean = { true }) {
    private val _tuning = MutableStateFlow(FIRST)
    private val _presets = MutableStateFlow(emptyList<Preset>())
    private val _favourites = MutableStateFlow(emptyList<Piece>())
    private val _history = MutableStateFlow(emptyList<Piece>())
    val tuning: StateFlow<Tuning> = _tuning
    val presets: StateFlow<List<Preset>> = _presets
    val favourites: StateFlow<List<Piece>> = _favourites
    val history: StateFlow<List<Piece>> = _history
    private var saving: Job? = null

    init {
        runCatching { read(JSONObject(file.readText())) }
    }

    fun set(t: Tuning) {
        _tuning.value = t
        save()
    }

    fun savePreset(name: String, t: Tuning, at: Long) {
        _presets.value = listOf(Preset(name, t, at)) + _presets.value.filter { it.name != name }
        save()
    }

    fun delete(p: Preset) {
        _presets.value -= p
        save()
    }

    fun isFavourite(seed: Long) = _favourites.value.any { it.seed == seed }

    /** Adds the piece or takes it away; true = it is a favourite now. */
    fun toggleFavourite(p: Piece): Boolean {
        val was = isFavourite(p.seed)
        _favourites.value = if (was) _favourites.value.filter { it.seed != p.seed } else listOf(p) + _favourites.value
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
        val o = JSONObject().put("version", 1).put("tuning", _tuning.value.toJson())
            .put("presets", JSONArray().also { a -> _presets.value.forEach { a.put(JSONObject().put("name", it.name).put("at", it.at).put("tuning", it.tuning.toJson())) } })
            .put("favourites", pieces(_favourites.value))
            .put("history", pieces(_history.value))
        runCatching {
            // A new file first, then the swap: half a file is never left behind.
            val new = File(file.path + ".new")
            new.writeText(o.toString())
            Files.move(new.toPath(), file.toPath(), StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE)
        }
    }

    private fun read(o: JSONObject) {
        o.optJSONObject("tuning")?.let { Tuning.from(it, known) }?.let { _tuning.value = it }
        _presets.value = o.optJSONArray("presets").objects().mapNotNull { p ->
            val t = p.optJSONObject("tuning")?.let { Tuning.from(it, known) } ?: return@mapNotNull null
            Preset(p.optString("name"), t, p.optLong("at"))
        }
        _favourites.value = pieces(o.optJSONArray("favourites"))
        _history.value = pieces(o.optJSONArray("history"))
    }

    private fun pieces(list: List<Piece>) = JSONArray().also { a ->
        list.forEach {
            a.put(
                JSONObject().put("seed", it.seed.toString()).put("key", it.key).put("valence", it.valence.toDouble())
                    .put("energy", it.energy.toDouble()).put("at", it.at).put("tuning", it.tuning.toJson()),
            )
        }
    }

    private fun pieces(a: JSONArray?) = a.objects().mapNotNull { p ->
        val t = p.optJSONObject("tuning")?.let { Tuning.from(it, known) } ?: return@mapNotNull null
        val seed = p.optString("seed").toLongOrNull() ?: return@mapNotNull null
        Piece(seed, p.optInt("key"), p.optDouble("valence", 0.5).toFloat(), p.optDouble("energy", 0.5).toFloat(), t, p.optLong("at"))
    }

    private fun JSONArray?.objects(): List<JSONObject> = if (this == null) emptyList() else (0 until length()).mapNotNull { optJSONObject(it) }

    companion object {
        const val HISTORY = 40
        val FIRST = Tuning.of("synthwave" to 60, "deephouse" to 40)
    }
}
