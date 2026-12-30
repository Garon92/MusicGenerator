// The thin bridge between the app and the engine.
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <charconv>
#include <jni.h>
#include "engine.h"

using namespace mg;

namespace {
struct Handle {
    AAssetManager* assets;
    jobject keep;                                   // the Java object must live as long as the pointer above
    std::atomic<double> slack{0};
    std::unique_ptr<Engine> engine;
};
Handle* of(jlong h) { return reinterpret_cast<Handle*>(h); }

float barPhase(const Mark& m, jlong frame, int rate) {
    double length = m.beats * 60.0 / m.bpm * rate;
    return clampf((float)((double)(frame - m.frame) / length), 0, 1);
}

// The order is the one of Tuning.params() in Kotlin.
void readParams(Settings& s, const jfloat* p, size_t count) {
    size_t k = 0;
    auto next = [&] { return k < count ? p[k++] : -1.f; };
    s.bpm = std::max(0.f, next());
    s.mood = (int)next();
    s.rhythm = (int)next();
    for (float& t : s.traits) t = next();
    s.variety = next(); s.surprise = next(); s.reverb = next(); s.bass = next(); s.swing = next();
    s.morphBars = std::max(0, (int)next());
    s.key = (int)next(); s.mode = (int)next(); s.metre = (int)next();
    s.families = (uint32_t)std::max(0.f, next());
    for (int& style : s.band) style = (int)next();
}

Settings settingsOf(JNIEnv* env, jintArray styles_, jfloatArray weights_, jfloatArray params_) {
    Settings s;
    jsize n = env->GetArrayLength(styles_);
    std::vector<jint> id((size_t)n);
    std::vector<jfloat> w((size_t)n), p(params_ ? (size_t)env->GetArrayLength(params_) : 0);
    env->GetIntArrayRegion(styles_, 0, n, id.data());
    env->GetFloatArrayRegion(weights_, 0, n, w.data());
    if (params_) env->GetFloatArrayRegion(params_, 0, (jsize)p.size(), p.data());
    for (jsize i = 0; i < n; i++) s.styles.push_back({id[(size_t)i], w[(size_t)i]});
    readParams(s, p.data(), p.size());
    return s;
}
}  // namespace

#define NATIVE(ret, name) extern "C" JNIEXPORT ret JNICALL Java_cz_garon_musicgenerator_engine_Native_##name

NATIVE(jlong, create)(JNIEnv* env, jobject, jobject assets, jint sampleRate, jlong seed, jint loaders, jint megabytes, jboolean offline) {
    auto* h = new Handle;
    h->keep = env->NewGlobalRef(assets);
    h->assets = AAssetManager_fromJava(env, assets);
    ReadFile read = [am = h->assets](const std::string& name) {
        std::vector<uint8_t> v;
        AAsset* a = AAssetManager_open(am, ("bank/" + name).c_str(), AASSET_MODE_STREAMING);
        if (!a) return v;
        v.resize((size_t)AAsset_getLength64(a));
        size_t got = 0;
        while (got < v.size()) { int n = AAsset_read(a, v.data() + got, v.size() - got); if (n <= 0) break; got += (size_t)n; }
        v.resize(got);
        AAsset_close(a);
        return v;
    };
    h->engine = std::make_unique<Engine>(read, sampleRate, (uint64_t)seed, loaders, (size_t)megabytes << 20);
    if (!offline) h->engine->slack = [h] { return h->slack.load(); };   // offline it may wait for its instruments
    return reinterpret_cast<jlong>(h);
}
NATIVE(void, destroy)(JNIEnv* env, jobject, jlong h) { jobject k = of(h)->keep; delete of(h); env->DeleteGlobalRef(k); }
NATIVE(jboolean, set)(JNIEnv* env, jobject, jlong h, jintArray s, jfloatArray w, jfloatArray p, jint revision) { return of(h)->engine->set(settingsOf(env, s, w, p), revision); }
NATIVE(void, lean)(JNIEnv* env, jobject, jlong h, jintArray s, jfloatArray w) { of(h)->engine->lean(settingsOf(env, s, w, nullptr).styles); }
// The genres of a piece, -1 = nobody.
static jintArray companyOf(JNIEnv* env, const Cast& cast) {
    const jint three[] = {cast.leader, cast.guest, cast.third};
    jintArray out = env->NewIntArray(3);
    env->SetIntArrayRegion(out, 0, 3, three);
    return out;
}
NATIVE(jintArray, coming)(JNIEnv* env, jobject, jlong h) { return companyOf(env, of(h)->engine->coming()); }
NATIVE(jintArray, cast)(JNIEnv* env, jobject, jintArray s, jfloatArray w, jlong seed) { return companyOf(env, castOf(settingsOf(env, s, w, nullptr).styles, (uint64_t)seed)); }
NATIVE(void, planRadio)(JNIEnv* env, jobject, jlong h, jintArray s, jfloatArray w, jfloatArray p, jint revision, jint bars) {
    of(h)->engine->planRadio(settingsOf(env, s, w, p), revision, bars);
}
NATIVE(jboolean, cancelRadio)(JNIEnv*, jobject, jlong h) { return of(h)->engine->cancelRadio(); }
NATIVE(jint, radioLeft)(JNIEnv*, jobject, jlong h) { return of(h)->engine->radioLeft(); }
NATIVE(void, skip)(JNIEnv*, jobject, jlong h) { of(h)->engine->skip(); }
NATIVE(void, setAndSkip)(JNIEnv* env, jobject, jlong h, jintArray s, jfloatArray w, jfloatArray p, jint revision) {
    of(h)->engine->setAndSkip(settingsOf(env, s, w, p), revision, true);
}
NATIVE(void, startOver)(JNIEnv*, jobject, jlong h) { of(h)->engine->startOver(); }
NATIVE(void, setLevels)(JNIEnv*, jobject, jlong h, jint drums, jint bass, jint backing, jint lead) {
    of(h)->engine->setLevels(drums, bass, backing, lead);
}
NATIVE(void, sing)(JNIEnv*, jobject, jlong h, jboolean on) { of(h)->engine->sing(on); }
NATIVE(jlong, reserveJump)(JNIEnv*, jobject, jlong h) { return (jlong)of(h)->engine->reserveJump(); }
// One row per change: bar, style count, (index, weight) pairs, Tuning.params().
static Timeline readScore(JNIEnv* env, jobjectArray rows) {
    Timeline timeline;
    for (int i = 0, count = env->GetArrayLength(rows); i < count; ++i) {
        auto row = (jfloatArray)env->GetObjectArrayElement(rows, i);
        std::vector<float> data((size_t)env->GetArrayLength(row));
        env->GetFloatArrayRegion(row, 0, (jsize)data.size(), data.data());
        env->DeleteLocalRef(row);
        if (data.size() < 2) return {};
        int n = (int)data[1];
        if (n < 1 || n > 5 || data.size() < (size_t)(2 + 2 * n)) return {};
        Settings s;
        for (int j = 0; j < n; ++j) s.styles.emplace_back((int)data[2 + 2 * j], data[3 + 2 * j]);
        size_t offset = 2 + 2 * n;
        readParams(s, data.data() + offset, data.size() - offset);
        timeline.push_back({(int)data[0], std::move(s)});
    }
    return timeline;
}
NATIVE(void, replay)(JNIEnv* env, jobject, jlong h, jlong seed, jint key, jint mode, jdouble tempo, jobjectArray rows, jint revision, jint generation, jint bar, jlong ticket) {
    auto score = readScore(env, rows);
    if (!score.empty()) of(h)->engine->replay((uint64_t)seed, key, mode, tempo, std::move(score), revision, generation, bar, (uint64_t)ticket);
}
NATIVE(jdoubleArray, songMap)(JNIEnv* env, jobject, jlong seed, jint key, jint mode, jdouble tempo, jobjectArray rows, jint generation) {
    auto bars = Engine::map((uint64_t)seed, key, mode, tempo, readScore(env, rows), generation);
    std::vector<double> data;
    data.reserve(11 * bars.size());
    for (const auto& b : bars) data.insert(data.end(), {(double)b.section, (double)b.bar, b.seconds, b.energy, b.bpm, b.activity, (double)b.parts,
                                                         (double)b.leader, (double)b.guest, (double)b.third, (double)b.way});
    auto out = env->NewDoubleArray((jsize)data.size());
    if (!data.empty()) env->SetDoubleArrayRegion(out, 0, (jsize)data.size(), data.data());
    return out;
}
NATIVE(jobjectArray, chordChart)(JNIEnv* env, jobject, jlong seed, jint key, jint mode, jdouble tempo, jobjectArray rows, jint generation) {
    auto chart = Engine::chordChart((uint64_t)seed, key, mode, tempo, readScore(env, rows), generation);
    jsize count = 0;
    for (const auto& bar : chart) count += (jsize)bar.changes.size();
    auto strings = env->FindClass("java/lang/String");
    if (!strings) return nullptr;
    auto out = env->NewObjectArray(count, strings, nullptr);
    if (!out) return nullptr;
    std::string row;
    // Locale-independent, with enough digits to recover the exact float phase.
    auto field = [&](auto value) {
        char text[32];
        auto end = std::to_chars(text, text + sizeof text, value).ptr;
        row.append(text, end);
        row += '\t';
    };
    jsize n = 0;
    for (size_t i = 0; i < chart.size(); ++i) for (const auto& c : chart[i].changes) {
        row.clear();
        field(i); field(chart[i].metre); field(c.phase);
        field(c.root); field(c.bass); field(c.mask); field((int)c.sharps);
        row += c.name;
        auto value = env->NewStringUTF(row.c_str());
        if (!value) return nullptr;
        env->SetObjectArrayElement(out, n++, value);
        env->DeleteLocalRef(value);
        if (env->ExceptionCheck()) return nullptr;
    }
    return out;
}
NATIVE(void, prepare)(JNIEnv*, jobject, jlong h) { of(h)->engine->prepare(); }
NATIVE(jboolean, busy)(JNIEnv*, jobject, jlong h) { return of(h)->engine->busy(); }
NATIVE(jboolean, prepared)(JNIEnv*, jobject, jlong h) { return of(h)->engine->prepared(); }
NATIVE(jlong, position)(JNIEnv*, jobject, jlong h) { return of(h)->engine->position(); }

NATIVE(void, render)(JNIEnv* env, jobject, jlong h, jobject buffer, jint frames, jfloat slack) {
#if defined(__aarch64__)
    // Numbers near zero are slow on some processors and nobody can hear them.
    static thread_local bool flush = [] { uint64_t v; asm volatile("mrs %0, fpcr" : "=r"(v)); asm volatile("msr fpcr, %0" : : "r"(v | (1u << 24))); return true; }();
    (void)flush;
#endif
    of(h)->slack = slack;
    of(h)->engine->render((float*)env->GetDirectBufferAddress(buffer), frames);
}

// levels of the 17 parts, low, middle | bar phase, bpm, beats, energy, bar, bars, bar of the piece, bars of the piece, key, home, mode, metre, section, change done, piece, seconds of the bar | 17 patches | 14 styles | brightness and liveliness of the piece
NATIVE(jboolean, now)(JNIEnv* env, jobject, jlong h, jlong frame, jfloatArray out) {
    Mark m; Meter q;
    if (!of(h)->engine->at(frame, &m, &q)) return false;
    constexpr int band = 17;                                   // the instruments, everything before the voice
    static_assert(band == CVoice);
    float v[76 + RoleCount]; int n = 0;
    for (int ch = 0; ch < band; ++ch) v[n++] = q.chan[ch];
    v[n++] = q.low; v[n++] = q.mid;
    v[n++] = barPhase(m, frame, of(h)->engine->rate());
    v[n++] = (float)m.bpm; v[n++] = m.beats; v[n++] = m.info.energy;
    for (int x : {m.info.bar, m.info.bars, m.info.pieceBar, m.info.pieceBars, m.info.key, m.info.home, m.info.mode, m.info.metre, (int)m.info.section}) v[n++] = (float)x;
    v[n++] = m.info.morph; v[n++] = (float)m.info.piece; v[n++] = (float)(m.beats * 60.0 / m.bpm);
    for (int ch = 0; ch < band; ++ch) v[n++] = (float)m.info.patch[ch];
    for (int x : m.info.source) v[n++] = (float)x;
    v[n++] = m.info.valence; v[n++] = m.info.liveliness;
    v[n++] = (float)m.info.startMode; v[n++] = (float)m.startKey; v[n++] = (float)m.cue; v[n++] = (float)m.revision;
    for (int x : m.info.assigned) v[n++] = (float)x;
    v[n++] = (float)m.info.generation;
    v[n++] = (float)m.info.leader; v[n++] = (float)m.info.guest; v[n++] = (float)m.info.third;
    v[n++] = m.info.voiced;
    env->SetFloatArrayRegion(out, 0, std::min(n, (int)env->GetArrayLength(out)), v);
    return true;
}
// Notes that began between two frames, five numbers each: seconds since then, what it was, key, strength and which of the genres of the piece played it.
NATIVE(jint, struck)(JNIEnv* env, jobject, jlong h, jlong after, jlong until, jfloatArray out) {
    Struck seen[64];
    float v[320];
    const int count = of(h)->engine->struck(after, until, seen, std::min(64, (int)env->GetArrayLength(out) / 5));
    const float rate = (float)of(h)->engine->rate();
    for (int i = 0; i < count; ++i) {
        const Strike& s = seen[i].strike;
        const float row[] = {(float)(until - seen[i].frame) / rate, (float)s.kind, (float)s.key, s.strength, (float)s.guest};
        std::copy(std::begin(row), std::end(row), v + 5 * i);
    }
    env->SetFloatArrayRegion(out, 0, 5 * count, v);
    return count;
}
NATIVE(jlong, seedAt)(JNIEnv*, jobject, jlong h, jlong frame) { Mark m; return of(h)->engine->at(frame, &m, nullptr) ? (jlong)m.info.seed : 0; }
NATIVE(jdouble, startBpmAt)(JNIEnv*, jobject, jlong h, jlong frame) { Mark m; return of(h)->engine->at(frame, &m, nullptr) ? m.info.startBpm : 0; }
NATIVE(jobjectArray, timelineAt)(JNIEnv* env, jobject, jlong h, jlong frame) {
    Mark m;
    if (!of(h)->engine->at(frame, &m, nullptr) || !m.timeline) return nullptr;
    auto rows = env->NewObjectArray((jsize)m.timeline->size(), env->FindClass("[F"), nullptr);
    int i = 0;
    for (const auto& entry : *m.timeline) {
        const auto& s = entry.settings;
        std::vector<float> data{(float)entry.bar, (float)s.styles.size()};
        for (auto [index, weight] : s.styles) data.insert(data.end(), {(float)index, weight});
        data.insert(data.end(), {s.bpm, (float)s.mood, (float)s.rhythm});
        for (float x : s.traits) data.push_back(x);
        data.insert(data.end(), {s.variety, s.surprise, s.reverb, s.bass, s.swing,
                                 (float)s.morphBars, (float)s.key, (float)s.mode, (float)s.metre, (float)s.families});
        for (int style : s.band) data.push_back((float)style);
        auto row = env->NewFloatArray((jsize)data.size());
        env->SetFloatArrayRegion(row, 0, (jsize)data.size(), data.data());
        env->SetObjectArrayElement(rows, i++, row);
        env->DeleteLocalRef(row);
    }
    return rows;
}
NATIVE(jstring, chordAt)(JNIEnv* env, jobject, jlong h, jlong frame) {
    Mark m;
    auto& engine = *of(h)->engine;
    if (!engine.at(frame, &m, nullptr)) return env->NewStringUTF("");
    const auto& chord = m.info.harmony->at(barPhase(m, frame, engine.rate()));
    return env->NewStringUTF(chord.name.c_str());
}
NATIVE(jstring, title)(JNIEnv* env, jobject, jlong seed, jfloat valence, jfloat energy, jboolean english) { return env->NewStringUTF(makeTitle((uint64_t)seed, valence, energy, english).c_str()); }
NATIVE(jstring, styles)(JNIEnv* env, jobject) {
    std::string s;
    for (const auto& x : styles()) {
        int parts = 0;
        for (int i = 0; i < BandCount; ++i)
            if (supportsBandPart(x, static_cast<BandPart>(i))) parts |= 1 << i;
        s += x.id + "\t" + x.family + "\t" + std::to_string(parts) + "\n";
    }
    return env->NewStringUTF(s.c_str());
}
// What "Auto" means for these styles: tempo, the eight traits, variety, surprise, reverb, bass, swing.
NATIVE(jfloatArray, automatic)(JNIEnv* env, jobject, jintArray s, jfloatArray w, jfloatArray p) {
    Spec x = Composer::preview(settingsOf(env, s, w, p));
    std::vector<float> v{x.bpm};
    for (float t : x.traits) v.push_back(t);
    for (float t : {x.variety, x.surprise, x.mix[MRev], clamp01(x.mix[MBass] - 0.5f), std::max(x.s8, x.s16)}) v.push_back(t);
    jfloatArray r = env->NewFloatArray((jsize)v.size());
    env->SetFloatArrayRegion(r, 0, (jsize)v.size(), v.data());
    return r;
}
