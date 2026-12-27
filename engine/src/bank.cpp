#include "bank.h"
#include "dsp.h"

#define STB_VORBIS_HEADER_ONLY
#include "../third_party/stb_vorbis.c"

namespace mg {

const Zone* Bank::find(int key, int vel, uint32_t turn, Articulation art) const {
    const Zone* any = nullptr;
    int bestDist = 1000;
    for (const Zone& z : zones) {
        if (key < z.keyLo || key > z.keyHi || z.art != art || turn % z.rrN != z.rr) continue;
        if (vel >= z.velLo && vel <= z.velHi) return &z;
        int d = vel < z.velLo ? z.velLo - vel : (vel > z.velHi ? vel - z.velHi : 0);
        if (d < bestDist) bestDist = d, any = &z;
    }
    return any;
}

// Recorded drums are mostly peaks and little body, so every piece gets the level it has in a finished mix (measured, dB).
static float kitGain(const std::string& kit, int key) {
    struct G { int key; float rock, jazz, brush; };
    static const G t[] = {{35, 8, 3, 6}, {36, 8, 3, 6}, {37, 2, 6, 0}, {38, 7, 8, 4}, {39, 0, 0, -3}, {40, 9, 8, 4}, {42, 3, 7, -4}, {44, -5, -2, -4}, {46, 2, 4, -1}, {47, 2, 4, -1},
                          {41, 5, 2, 4}, {43, 5, 2, 4}, {45, 5, 2, 4}, {48, 5, 3, 4}, {50, 6, 3, 4}, {49, 4, -2, 0}, {57, 4, -2, 0}, {51, 3, 6, -2}, {53, 1, 3, -2}, {59, 3, 5, -2}};
    int c = kit == "kit_rock" ? 0 : (kit == "kit_jazz" ? 1 : (kit == "kit_brush" ? 2 : -1));
    if (c >= 0) for (auto& g : t) if (g.key == key) return c == 0 ? g.rock : (c == 1 ? g.jazz : g.brush);
    return 0;
}

std::shared_ptr<Bank> decodeBank(const std::string& name, const std::vector<uint8_t>& f) {
    if (f.size() < 32 || std::memcmp(f.data(), "MGI2", 4) != 0) return nullptr;
    auto u32 = [&](size_t at) { uint32_t v; std::memcpy(&v, &f[at], 4); return v; };
    auto f32 = [&](size_t at) { float v; std::memcpy(&v, &f[at], 4); return v; };
    auto b = std::make_shared<Bank>();
    b->name = name;
    b->sr = (int)u32(8);
    b->channels = (int)u32(12);
    uint32_t frames = u32(16), nz = u32(20);
    b->lead = f32(24);
    size_t at = 28;
    if (nz > (f.size() - at - 4) / 32 || !frames || (b->channels != 1 && b->channels != 2)) return nullptr;
    for (uint32_t i = 0; i < nz; i++, at += 32) {
        Zone z{f[at], f[at + 1], f[at + 2], f[at + 3], f[at + 4], std::max<uint8_t>(1, f[at + 5]), f32(at + 8), f32(at + 12), u32(at + 16), u32(at + 20), u32(at + 24), u32(at + 28)};
        if (z.len < 4 || (uint64_t)z.start + z.len > frames || z.rr >= z.rrN ||
            (z.loopLen && (z.loopLen < 4 || (uint64_t)z.loop + z.loopLen + 2 > z.len)) ||
            f[at + 6] > (uint8_t)Articulation::Resonance) return nullptr;
        z.art = (Articulation)f[at + 6];
        z.gain *= dbToGain(kitGain(name, z.keyLo));
        b->zones.push_back(z);
    }
    uint32_t n = u32(at);
    at += 4;
    if (n > f.size() - at || n > INT32_MAX || frames > INT32_MAX / (uint32_t)b->channels) return nullptr;
    // Decode directly into the bank. Holding a second copy of the complete
    // stereo piano during preload cost more memory than the whole kit.
    std::unique_ptr<stb_vorbis, decltype(&stb_vorbis_close)> stream(
        stb_vorbis_open_memory(f.data() + at, (int)n, nullptr, nullptr), stb_vorbis_close);
    if (!stream) return nullptr;
    const auto info = stb_vorbis_get_info(stream.get());
    if (info.channels != b->channels || info.sample_rate != (uint32_t)b->sr ||
        stb_vorbis_stream_length_in_samples(stream.get()) != frames) return nullptr;
    b->pcm.resize(((size_t)frames + 8) * b->channels);
    int got = stb_vorbis_get_samples_short_interleaved(stream.get(), b->channels, b->pcm.data(), (int)frames * b->channels);
    if (got != (int)frames) return nullptr;
    return b;
}

// ---------------------------------------------------------------- synthesised drums

namespace {
struct KitSpec {
    const char* id;
    float kF0, kF1, kDrop, kLen, kClick, kDrive;       // kick
    float sTone, sNoise, sLen, sDrive, sHz;            // snare
    float clapLen, hatLen, openLen, hatHz, hatMetal;   // clap and hats
    float crush;
};
const KitSpec kKits[] = {
    {"909", 230, 48, 0.030f, 0.32f, 0.55f, 1.6f, 0.55f, 0.75f, 0.16f, 1.3f, 190, 0.17f, 0.045f, 0.30f, 7800, 0.55f, 0},
    {"808", 120, 43, 0.045f, 0.75f, 0.25f, 1.2f, 0.70f, 0.55f, 0.14f, 1.1f, 175, 0.20f, 0.035f, 0.34f, 7200, 0.85f, 0},
    {"trap", 150, 46, 0.040f, 0.36f, 0.45f, 1.9f, 0.45f, 0.95f, 0.17f, 1.6f, 200, 0.22f, 0.026f, 0.28f, 8600, 0.65f, 0},
    {"techno", 260, 45, 0.024f, 0.30f, 0.70f, 3.2f, 0.45f, 0.70f, 0.13f, 1.7f, 210, 0.15f, 0.040f, 0.24f, 8200, 0.60f, 0},
    {"deep", 170, 47, 0.028f, 0.30f, 0.30f, 1.3f, 0.45f, 0.55f, 0.12f, 1.1f, 185, 0.19f, 0.048f, 0.27f, 7000, 0.45f, 0},
    {"trance", 280, 49, 0.026f, 0.27f, 0.75f, 2.2f, 0.45f, 0.85f, 0.17f, 1.4f, 195, 0.21f, 0.038f, 0.26f, 8800, 0.45f, 0},
    {"dnb", 240, 52, 0.022f, 0.20f, 0.85f, 2.0f, 0.85f, 0.90f, 0.19f, 2.0f, 205, 0.16f, 0.034f, 0.22f, 8600, 0.50f, 0},
    {"dub", 200, 44, 0.032f, 0.34f, 0.65f, 2.4f, 0.80f, 1.00f, 0.24f, 2.2f, 185, 0.24f, 0.036f, 0.26f, 8000, 0.55f, 0},
    {"lofi", 150, 50, 0.030f, 0.24f, 0.25f, 1.5f, 0.70f, 0.55f, 0.13f, 1.4f, 180, 0.15f, 0.040f, 0.22f, 5600, 0.35f, 0.45f},
    {"wave", 210, 47, 0.034f, 0.30f, 0.55f, 1.8f, 0.80f, 1.00f, 0.30f, 1.8f, 170, 0.26f, 0.050f, 0.32f, 7000, 0.50f, 0},
    {"electro", 180, 45, 0.036f, 0.46f, 0.45f, 1.5f, 0.75f, 0.80f, 0.16f, 1.5f, 190, 0.18f, 0.034f, 0.30f, 7600, 0.80f, 0},
    {"garage", 190, 50, 0.024f, 0.22f, 0.55f, 1.5f, 0.55f, 0.65f, 0.12f, 1.3f, 215, 0.15f, 0.036f, 0.22f, 8000, 0.55f, 0},
    {"chip", 320, 60, 0.050f, 0.16f, 0.10f, 6.0f, 0.10f, 1.00f, 0.12f, 1.0f, 220, 0.12f, 0.030f, 0.14f, 6500, 0.0f, 0.9f},
};
constexpr float SR = 44100;

struct Drum {
    std::vector<float> x;
    Rng r;
    Drum(float sec, uint64_t seed) : x((size_t)(sec * SR), 0.f), r(seed) {}
    int n() const { return (int)x.size(); }
};
void norm(std::vector<float>& x, float peak = 0.89f) { float m = 1e-6f; for (float v : x) m = std::max(m, std::fabs(v)); for (float& v : x) v *= peak / m; }
void fadeEnd(std::vector<float>& x) { size_t f = std::min<size_t>(x.size() / 4, 600); for (size_t i = 0; i < f; i++) x[x.size() - 1 - i] *= (float)i / (float)f; }

std::vector<float> kick(const KitSpec& k, Rng& r) {
    float len = k.kLen * r.range(0.85f, 1.2f), f0 = k.kF0 * r.range(0.85f, 1.15f), f1 = k.kF1 * r.range(0.95f, 1.08f), drop = k.kDrop * r.range(0.85f, 1.2f), drive = k.kDrive * r.range(0.85f, 1.2f);
    Drum d(len * 2.4f + 0.05f, r.next());
    float ph = 0, lp = 0;
    for (int i = 0; i < d.n(); i++) {
        float t = (float)i / SR;
        float f = f1 + (f0 - f1) * std::exp(-t / drop) + f0 * 2.2f * k.kClick * std::exp(-t / 0.0028f);
        ph += f / SR;
        float env = std::min(1.f, t / 0.0006f) * (t < len * 0.25f ? 1.f : std::exp(-(t - len * 0.25f) / (len * 0.42f)));
        float s = std::sin(2 * kPi * ph);
        if (k.crush > 0.8f) s = s > 0 ? 1.f : -1.f;
        s = fastTanh(s * drive) / fastTanh(drive);
        float click = d.r.range(-1, 1); lp += 0.35f * (click - lp);
        d.x[(size_t)i] = s * env + lp * k.kClick * 0.5f * std::exp(-t / 0.0035f);
    }
    return d.x;
}
std::vector<float> snare(const KitSpec& k, Rng& r, uint64_t take) {
    float len = k.sLen * r.range(0.9f, 1.15f), hz = k.sHz * r.range(0.93f, 1.08f);
    Drum d(len * 3.2f, take);
    Svf bp, hp; bp.set(SR, 2300 * r.range(0.8f, 1.3f), 0.25f); hp.set(SR, 900, 0.2f);
    float p1 = 0, p2 = 0;
    for (int i = 0; i < d.n(); i++) {
        float t = (float)i / SR, drop = 1 + 0.6f * std::exp(-t / 0.012f);
        p1 += hz * drop / SR; p2 += hz * 1.73f * drop / SR;
        float tone = (std::sin(2 * kPi * p1) + 0.55f * std::sin(2 * kPi * p2)) * std::exp(-t / (len * 0.42f));
        float w = d.r.range(-1, 1), noise = (0.7f * hp.high(w) + 0.9f * bp.band(w)) * (0.65f * std::exp(-t / (len * 0.55f)) + 0.6f * std::exp(-t / 0.012f));
        d.x[(size_t)i] = fastTanh((tone * k.sTone + noise * k.sNoise) * k.sDrive);
    }
    return d.x;
}
std::vector<float> clap(const KitSpec& k, Rng& r, uint64_t take) {
    float len = k.clapLen * r.range(0.9f, 1.2f), gap = r.range(0.0085f, 0.012f);
    Drum d(len * 3.2f, take);
    Svf bp, hp; bp.set(SR, r.range(1000, 1500), 0.35f); hp.set(SR, 650, 0.1f);
    for (int i = 0; i < d.n(); i++) {
        float t = (float)i / SR, e = 0;
        for (int b = 0; b < 3; b++) { float u = t - (float)b * gap; if (u >= 0) e = std::max(e, std::exp(-u / 0.0042f) * (0.75f + 0.1f * (float)b)); }
        float u = t - 3 * gap; if (u >= 0) e = std::max(e, std::exp(-u / (len * 0.6f)));
        float w = d.r.range(-1, 1);
        d.x[(size_t)i] = fastTanh((bp.band(w) * 1.7f + 0.35f * hp.high(w)) * e * 1.6f);
    }
    return d.x;
}
std::vector<float> metal(const KitSpec& k, float len, uint64_t take, uint64_t tune, float hz, float ring, float noiseLvl) {
    Drum d(std::min(3.0f, len * 5.f), take);
    Rng t(tune);
    static const float ratio[6] = {2.0f, 3.0f, 4.16f, 5.43f, 6.79f, 8.21f};
    float ph[6], base = 40.f * t.range(0.95f, 1.08f) * (ring > 0 ? 1.35f : 1.f);
    for (float& p : ph) p = d.r.f();
    Svf h1, h2; h1.set(SR, hz, 0.15f); h2.set(SR, hz * 0.8f, 0.05f);
    for (int i = 0; i < d.n(); i++) {
        float tt = (float)i / SR, m = 0;
        for (int q = 0; q < 6; q++) { ph[q] += base * ratio[q] * (q > 2 ? 1.37f : 1.9f) * 2.3f / SR; ph[q] -= std::floor(ph[q]); m += ph[q] < 0.5f ? 1.f : -1.f; }
        float w = d.r.range(-1, 1);
        float s = m * 0.24f * k.hatMetal + w * noiseLvl;
        s = h2.high(h1.high(s));
        float env = std::min(1.f, tt / 0.0008f) * (0.75f * std::exp(-tt / len) + 0.25f * std::exp(-tt / (len * 0.25f)));
        if (ring > 0) env = 0.6f * std::exp(-tt / 0.02f) + 0.4f * std::exp(-tt / len);
        d.x[(size_t)i] = s * env;
    }
    return d.x;
}
std::vector<float> tonal(float f0, float f1, float drop, float len, float noise, uint64_t take) {
    Drum d(len * 3.5f, take);
    float ph = 0, lp = 0;
    for (int i = 0; i < d.n(); i++) {
        float t = (float)i / SR;
        ph += (f1 + (f0 - f1) * std::exp(-t / drop)) / SR;
        lp += 0.4f * (d.r.range(-1, 1) - lp);
        d.x[(size_t)i] = std::sin(2 * kPi * ph) * std::exp(-t / len) * std::min(1.f, t / 0.0007f) + lp * noise * std::exp(-t / 0.006f);
    }
    return d.x;
}
std::vector<float> cowbell(uint64_t take) {
    Drum d(0.4f, take);
    Svf bp; bp.set(SR, 1500, 0.4f);
    float a = 0, b = 0;
    for (int i = 0; i < d.n(); i++) {
        float t = (float)i / SR;
        a += 545 / SR; b += 815 / SR; a -= std::floor(a); b -= std::floor(b);
        float s = (a < 0.5f ? 1.f : -1.f) + (b < 0.5f ? 1.f : -1.f);
        d.x[(size_t)i] = bp.band(s) * (0.6f * std::exp(-t / 0.018f) + 0.4f * std::exp(-t / 0.10f));
    }
    return d.x;
}
std::vector<float> shaker(uint64_t take, float len) {
    Drum d(len * 3, take);
    Svf h; h.set(SR, 6200, 0.2f);
    for (int i = 0; i < d.n(); i++) { float t = (float)i / SR; d.x[(size_t)i] = h.high(d.r.range(-1, 1)) * std::min(1.f, t / (len * 0.35f)) * std::exp(-t / (len * 0.6f)); }
    return d.x;
}
}  // namespace

std::shared_ptr<Bank> renderKit(const std::string& name) {
    size_t c1 = name.find(':'), c2 = name.find(':', c1 + 1);
    std::string id = name.substr(c1 + 1, c2 == name.npos ? name.npos : c2 - c1 - 1);
    uint64_t seed = c2 == name.npos ? 1 : std::strtoull(name.c_str() + c2 + 1, nullptr, 10);
    const KitSpec* spec = nullptr;
    for (auto& k : kKits) if (id == k.id) spec = &k;
    if (!spec) return nullptr;
    const KitSpec& k = *spec;
    Rng r(combine(seed, hashStr(id)));
    auto b = std::make_shared<Bank>();
    b->name = name;
    b->sr = (int)SR;
    b->channels = 1;
    b->pcm.assign(64, 0);
    auto add = [&](int key, std::vector<std::vector<float>> takes, float level) {
        for (size_t i = 0; i < takes.size(); i++) {
            auto& x = takes[i];
            if (k.crush > 0) {  // an old sampler: fewer steps, held samples
                float held = 0; int hold = k.crush > 0.8f ? 4 : 2; float q = k.crush > 0.8f ? 12.f : 60.f;
                for (size_t n = 0; n < x.size(); n++) { if (n % (size_t)hold == 0) held = std::round(x[n] * q) / q; x[n] = held; }
            }
            if (key != 36) {                                     // the top octave of raw noise is only harsh
                Biquad lp; lp.lowpass(SR, key == 38 || key == 39 ? 9000.f : 11500.f, 0.6f);
                lp.run(x.data(), (int)x.size(), 0);
            }
            norm(x);
            // The same yardstick as for the recorded kits: short-term level, but never less than half the peak.
            float e = 0, m = 0; float a = 1.f / (0.02f * SR);
            for (float v : x) { e += a * (v * v - e); m = std::max(m, e); }
            float lvl = std::max(0.89f * (key == 42 || key == 46 || key == 44 || key == 51 ? 0.8f : 0.55f), std::sqrt(m));
            fadeEnd(x);
            Zone z{(uint8_t)key, (uint8_t)key, 0, 127, (uint8_t)i, (uint8_t)takes.size(), (float)key, 0.35f / lvl * level, (uint32_t)b->pcm.size(), (uint32_t)x.size(), 0, 0};
            b->zones.push_back(z);
            for (float v : x) b->pcm.push_back((int16_t)std::lround(clampf(v, -1, 1) * 32000));
            b->pcm.insert(b->pcm.end(), 32, 0);
        }
    };
    uint64_t t = r.next();
    { Rng q(t); add(36, {kick(k, q)}, 1); }
    { Rng q(t + 1), q2(t + 1); add(38, {snare(k, q, t + 10), snare(k, q2, t + 11)}, 1); }
    { Rng q(t + 2), q2(t + 2); add(39, {clap(k, q, t + 12), clap(k, q2, t + 13)}, 1); }
    float hz = k.hatHz * r.range(0.9f, 1.1f), noise = 1.f - 0.6f * k.hatMetal;
    add(42, {metal(k, k.hatLen, t + 14, t, hz, 0, noise), metal(k, k.hatLen, t + 15, t, hz, 0, noise), metal(k, k.hatLen * 0.85f, t + 16, t, hz, 0, noise)}, 1);
    add(44, {metal(k, k.hatLen * 0.6f, t + 17, t, hz * 0.9f, 0, noise)}, 0.8f);
    add(46, {metal(k, k.openLen, t + 18, t, hz * 0.95f, 0, noise)}, 1);
    add(49, {metal(k, 0.85f, t + 19, t + 5, hz * 0.62f, 0, 1.0f)}, 1);
    add(51, {metal(k, 0.50f, t + 20, t + 6, hz * 0.75f, 1, 0.35f), metal(k, 0.50f, t + 21, t + 6, hz * 0.75f, 1, 0.35f)}, 0.9f);
    float tm = r.range(0.9f, 1.12f);
    add(41, {tonal(150 * tm, 82 * tm, 0.05f, 0.22f, 0.25f, t + 22)}, 1);
    add(45, {tonal(205 * tm, 112 * tm, 0.05f, 0.19f, 0.25f, t + 23)}, 1);
    add(50, {tonal(270 * tm, 150 * tm, 0.05f, 0.16f, 0.25f, t + 24)}, 1);
    add(37, {tonal(2000, 1680 * tm, 0.004f, 0.012f, 0.7f, t + 25)}, 1);
    add(56, {cowbell(t + 26)}, 1);
    add(62, {tonal(400, 370, 0.02f, 0.06f, 0.2f, t + 27)}, 1);
    add(64, {tonal(240, 215, 0.02f, 0.09f, 0.2f, t + 28)}, 1);
    add(70, {shaker(t + 29, 0.045f), shaker(t + 30, 0.045f)}, 1);
    add(71, {shaker(t + 31, 0.06f)}, 0.85f);
    add(54, {metal(k, 0.09f, t + 32, t + 9, 6400, 0, 0.9f)}, 0.9f);
    return b;
}

// ---------------------------------------------------------------- store

BankStore::BankStore(ReadFile r, int workers, size_t b) : read(std::move(r)), budget(b) {
    for (int i = 0; i < workers; i++) threads.emplace_back([this] { work(); });
}
BankStore::~BankStore() {
    { std::lock_guard l(m); quit = true; }
    todo.notify_all();
    for (auto& t : threads) t.join();
}
void BankStore::request(const std::string& name) {
    std::lock_guard l(m);
    Entry& e = all[name];
    e.used = ++clock;
    if (e.bank || e.loading || e.broken) return;
    e.loading = true;
    queue.push_back(name);
    todo.notify_one();
}
void BankStore::need(const std::vector<std::string>& names) {
    { std::lock_guard l(m); needed = names; }
    for (auto& n : names) request(n);
}
bool BankStore::settled(const std::string& name) {
    if (get(name)) return true;
    std::lock_guard l(m);
    return all[name].broken;
}
std::shared_ptr<Bank> BankStore::get(const std::string& name) {
    { std::lock_guard l(m); auto it = all.find(name); if (it != all.end()) { it->second.used = ++clock; if (it->second.bank || it->second.loading || it->second.broken) return it->second.bank; } }
    request(name);
    return nullptr;
}
std::shared_ptr<Bank> BankStore::wait(const std::string& name) {
    request(name);
    std::unique_lock l(m);
    done.wait(l, [&] { return !all[name].loading; });
    return all[name].bank;
}
void BankStore::idle() {
    std::unique_lock l(m);
    done.wait(l, [&] { return queue.empty() && busy == 0; });
}
size_t BankStore::bytes() {
    std::lock_guard l(m);
    size_t n = 0;
    for (auto& [k, e] : all) if (e.bank) n += e.bank->bytes();
    return n;
}
void BankStore::trim() {  // called with the lock held; drops what nobody plays, the longest unused first
    for (;;) {
        size_t n = 0;
        std::string oldest;
        uint64_t when = ~0ull;
        for (auto& [k, e] : all) {
            if (!e.bank) continue;
            n += e.bank->bytes();
            if (e.bank.use_count() == 1 && e.used < when && std::find(needed.begin(), needed.end(), k) == needed.end()) when = e.used, oldest = k;
        }
        if (n <= budget || oldest.empty()) return;
        all.erase(oldest);
    }
}
void BankStore::work() {
    std::unique_lock l(m);
    for (;;) {
        todo.wait(l, [&] { return quit || !queue.empty(); });
        if (quit) return;
        std::string name = queue.front();
        queue.erase(queue.begin());
        busy++;
        l.unlock();
        std::shared_ptr<Bank> b;
        if (name.rfind("syn:", 0) == 0) b = renderKit(name);
        else { auto f = read(name + ".mgi"); if (!f.empty()) b = decodeBank(name, f); }
        l.lock();
        Entry& e = all[name];
        e.bank = b;
        e.loading = false;
        e.broken = !b;
        if (!b) failed++;
        busy--;
        trim();
        done.notify_all();
    }
}

}  // namespace mg
