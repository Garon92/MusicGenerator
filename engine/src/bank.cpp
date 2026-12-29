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
    static const G t[] = {{35, 8, 3, 6}, {36, 8, 3, 6}, {37, 2, 6, 0}, {38, 7, 8, 4}, {39, 0, 0, -3}, {40, 9, 8, 4}, {42, 5, 7, -4}, {44, -5, -2, -4}, {46, 4, 4, -1}, {47, 4, 4, -1},
                          {41, 5, 2, 4}, {43, 5, 2, 4}, {45, 5, 2, 4}, {48, 5, 3, 4}, {50, 6, 3, 4}, {49, 6, -2, 0}, {57, 6, -2, 0}, {51, 5, 6, -2}, {53, 3, 3, -2}, {59, 5, 5, -2}};
    int c = kit == "kit_rock" || kit == "kit_loud" || kit == "kit_studio" ? 0 : (kit == "kit_jazz" ? 1 : (kit == "kit_brush" ? 2 : -1));
    if (c >= 0) for (auto& g : t) if (g.key == key) return c == 0 ? g.rock : (c == 1 ? g.jazz : g.brush);
    return 0;
}

// A bank has one scheduling lead, but individual bows and breaths can
// take twice that long to speak. Look for two consecutive 5 ms windows
// with appreciable energy, avoiding an isolated click or a noisy breath.
// Both channels contribute even when the microphones are out of phase.
static uint32_t onsetFrames(const Bank& b, const Zone& z) {
    const uint32_t hop = std::max(1, b.sr / 200);
    float level[60]{};
    int count = (int)std::min(60u, z.len / hop);
    float peak = 0;
    const int16_t* in = b.pcm.data() + (size_t)z.start * b.channels;
    for (int i = 0; i < count; ++i) {
        float e = 0;
        for (size_t j = 0; j < (size_t)hop * b.channels; ++j) {
            float v = *in++;
            e += v * v;
        }
        level[i] = e;
        peak = std::max(peak, e);
    }
    for (int i = 0; i + 1 < count; ++i)
        if (level[i] >= peak * .20f && level[i + 1] >= peak * .12f) return i * hop;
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
    if (b->lead > .012f)
        for (auto& z : b->zones)
            if (z.art == Articulation::Attack) z.onset = onsetFrames(*b, z);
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
    {"two_step", 204, 53, 0.017f, 0.165f, 0.74f, 1.5f, 0.48f, 0.89f, 0.12f, 1.4f, 221, 0.14f, 0.032f, 0.19f, 7520, 0.51f, 0},
    {"chip", 320, 60, 0.050f, 0.16f, 0.10f, 6.0f, 0.10f, 1.00f, 0.12f, 1.0f, 220, 0.12f, 0.030f, 0.14f, 6500, 0.0f, 0.9f},
    {"dembow", 205, 48, 0.017f, 0.24f, 0.56f, 2.2f, 0.62f, 0.9f, 0.107f, 1.55f, 268, 0.12f, 0.028f, 0.15f, 7750, 0.35f, 0},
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
    // Keep the head tuning fixed. Where the stick lands changes the
    // transient, wire decay and the amount of the higher mode.
    Rng contact(take);
    float len = k.sLen * r.range(0.9f, 1.15f) * contact.range(0.68f, 1.01f);
    float hz = k.sHz * r.range(0.93f, 1.08f);
    float ring = contact.range(0.26f, 0.62f);
    Drum d(len * 3.2f, take);
    Svf bp, hp; bp.set(SR, 2300 * r.range(0.8f, 1.3f), 0.25f); hp.set(SR, 900, 0.2f);
    float p1 = 0, p2 = 0;
    for (int i = 0; i < d.n(); i++) {
        float t = (float)i / SR, drop = 1 + 0.6f * std::exp(-t / 0.012f);
        p1 += hz * drop / SR; p2 += hz * 1.73f * drop / SR;
        float tone = (std::sin(2 * kPi * p1) + ring * std::sin(2 * kPi * p2)) * std::exp(-t / (len * 0.42f));
        float w = d.r.range(-1, 1), noise = (0.7f * hp.high(w) + 0.9f * bp.band(w)) * (0.65f * std::exp(-t / (len * 0.55f)) + 0.6f * std::exp(-t / 0.012f));
        d.x[(size_t)i] = fastTanh((tone * k.sTone + noise * k.sNoise) * k.sDrive);
    }
    return d.x;
}
std::vector<float> clap(const KitSpec& k, Rng& r, uint64_t take) {
    Rng hands(take);
    float len = k.clapLen * r.range(0.79f, 1.03f) * hands.range(0.76f, 1.04f);
    float gap = r.range(0.0085f, 0.012f) * hands.range(0.85f, 1.1f);
    Drum d(len * 3.2f, take);
    Svf bp, hp; bp.set(SR, r.range(1000, 1500) * hands.range(0.89f, 1.08f), 0.35f); hp.set(SR, 650, 0.1f);
    for (int i = 0; i < d.n(); i++) {
        float t = (float)i / SR, e = 0;
        for (int b = 0; b < 3; b++) { float u = t - (float)b * gap; if (u >= 0) e = std::max(e, std::exp(-u / 0.0042f) * (0.75f + 0.1f * (float)b)); }
        float u = t - 3 * gap; if (u >= 0) e = std::max(e, std::exp(-u / (len * 0.6f)));
        float w = d.r.range(-1, 1);
        d.x[(size_t)i] = fastTanh((bp.band(w) * 1.42f + 0.23f * hp.high(w)) * e * 1.48f);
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

// Feed the saturated kick back through a dark, diffuse room. Offsetting
// the paths by fractions of a bass cycle keeps the tail moving. Duck the
// return under the direct hit, then clear it before the next downbeat.
void rumble(std::vector<float>& kick, float hz) {
    std::vector<float> wet(kick.size());
    for (float cycles : {4.1f, 5.85f, 7.24f, 9.02f}) {
        size_t delay = (size_t)(cycles * SR / hz);
        for (size_t i = delay; i < wet.size(); i++)
            wet[i] += kick[i - delay] * 0.34f + wet[i - delay] * 0.12f;
    }
    Biquad hp, lp;
    hp.highpass(SR, 32);
    lp.lowpass(SR, 149);
    hp.run(wet.data(), (int)wet.size(), 0);
    lp.run(wet.data(), (int)wet.size(), 0);
    for (size_t i = 0; i < wet.size(); ++i) {
        float t = (float)i / SR;
        float x = clamp01((t - 0.134f) / 0.107f);
        float pump = x * x * (3 - 2 * x) * clamp01((0.433f - t) / 0.123f);
        kick[i] += 0.69f * pump * fastTanh(2.1f * wet[i]);
    }
}

// Hard dance: keep the impact at one pitch and tune only the distorted
// sustain. Precompute the octave when the bank loads, outside playback.
std::vector<float> hardKick(int midi, uint64_t seed) {
    Drum d(.378f, seed);
    Svf air, knock, throat;
    air.set(SR, 4200.f, .55f);
    knock.set(SR, d.r.range(760, 1040), .33f);
    throat.set(SR, d.r.range(310, 420), .48f);
    float f = midiToHz(midi), head = 0, tail = 0;
    const float fall = d.r.range(.012f, .016f);
    for (int i = 0; i < d.n(); ++i) {
        float t = i / SR;
        head += 2*kPi/SR * (67 + 235*std::exp(-t/fall) + 940*std::exp(-t/.0017f));
        float strike = std::sin(head);
        float noise = air.band(d.r.range(-1,1)) * std::exp(-t/.009f);
        float bite = knock.band(fastTanh(3.8f*strike));
        float hit = fastTanh(2.7f*strike + 2.4f*bite + 1.8f*noise);
        float open = clamp01((t-.054f)/.073f);
        float bend = 1.f + .34f*std::exp(-t/.037f) - .07f*std::exp(-std::abs(t-.113f)/.029f);
        tail += 2*kPi/SR * f*bend;
        float body = std::sin(tail);
        float growl = fastTanh(3.4f*(body + .32f*std::sin(tail*2+.23f)));
        float vowel = throat.band(growl);
        float low = fastTanh(1.47f*growl + 2.35f*vowel) + .42f*body;
        d.x[i] = clamp01(t*5900) * (hit * std::exp(-std::max(0.f,t-.039f)/.033f)
            + .54f*low*open*clamp01((.373f-t)/.088f));
    }
    Biquad hp;
    hp.highpass(SR, 28);
    hp.run(d.x.data(), d.n(), 0);
    return d.x;
}

std::vector<float> clubKick(bool breaks, uint64_t seed) {
    Drum d(breaks ? 0.25f : 0.44f, seed);
    float hz = breaks ? d.r.range(53, 59) : d.r.range(45, 49);
    float slope = d.r.range(0.94f, 1.06f) * (breaks ? 0.0125f : 0.017f);
    Svf click, shell;
    click.set(SR, d.r.range(2650, 3800), 0.58f);
    shell.set(SR, d.r.range(1010, 1430), 0.69f);
    float phase = 0;
    for (int i = 0; i < d.n(); i++) {
        float t = (float)i / SR;
        // A very fast beater impact followed by the slower fall of the
        // head. The octave adds weight on speakers that cannot play 46 Hz.
        float fall = std::exp(-t / slope);
        phase += 2 * kPi / SR * (hz + 146 * fall + 610 * std::exp(-t / 0.0016f));
        float tone = std::sin(phase) + (breaks ? 0.39f : 0.25f) * std::sin(2 * phase);
        float body = fastTanh(tone * ((breaks ? 1.5f : 2.45f) + 1.7f * fall));
        float env = breaks ? std::exp(-std::max(0.f, t - 0.034f) / 0.042f)
                           : std::exp(-std::max(0.f, t - 0.080f) / 0.043f);
        float tick = fastTanh(2.3f * click.band(d.r.range(-1, 1))) * std::exp(-t / 0.005f);
        // A short, midrange knock tied to the head rather than extra
        // broadband noise. The low tail keeps its original pitch.
        float knock = shell.band(body) * std::exp(-t / (breaks ? .012f : .020f));
        d.x[i] = std::min(t * 4000, 1.f) * (body * env + .64f * tick + .50f * knock);
    }
    if (!breaks) rumble(d.x, hz);
    return d.x;
}

// Independently tuned drum head, shell, stick and snare wires. The two
// delayed wire bursts spread the crack over the front of the stroke.
std::vector<float> clubSnare(bool breaks, bool ghost, uint64_t seed, uint64_t take) {
    Drum d(breaks ? 0.32f : 0.28f, take);
    Rng tune(seed);
    float hz = tune.range(184, 203) * (breaks ? 1.f : 1.15f);
    float decay = tune.range(0.052f, 0.065f) * (ghost ? 0.6f : 1) * d.r.range(0.7f, 1.f);
    const float snap = d.r.range(0.78f, 1.08f);
    Svf wire, stick, mid;
    wire.set(SR, 1700, 0.23f);
    stick.set(SR, tune.range(3100, 3950), 0.68f);
    mid.set(SR, tune.range(1120, 1500), 0.56f);
    float phase = 0;
    for (int i = 0; i < d.n(); ++i) {
        float t = (float)i / SR;
        phase += 2 * kPi * hz / SR * (1 + (ghost ? 0.23f : 0.74f) * std::exp(-t / 0.009f));
        float shell = std::sin(phase) + 0.64f * std::sin(1.69f * phase) * std::exp(-t / 0.042f);
        float w = d.r.range(-1, 1);
        float crack = (1.55f * stick.band(w) + (breaks ? 1.95f : 1.2f) * mid.band(w))
                      * std::exp(-t / (breaks ? .023f : .018f));
        float tail = std::exp(-t / decay);
        float buzz = 0.85f * tail + 0.63f * std::exp(-std::fabs(t - 0.008f) / 0.003f)
                                 + 0.38f * std::exp(-std::fabs(t - 0.023f) / 0.007f);
        float body = shell * std::exp(-t / (breaks ? 0.047f : 0.032f));
        float dry = body + wire.high(w) * buzz * (breaks ? .65f : .86f) + crack * (ghost ? .2f : snap);
        d.x[i] = std::min(t * 5000, 1.f) * fastTanh(dry * (ghost ? 1.f : breaks ? 2.7f : 1.9f));
    }
    return d.x;
}

// A narrow, lower stick hit gives fast hats definition under a noisy
// lead. The brighter wash and the darker strike decay independently.
std::vector<float> clubHat(const KitSpec& k, bool breaks, float length, uint64_t seed, uint64_t take) {
    float hz = breaks ? 6900.f : 7850.f;
    auto x = metal(k, length, take, seed, hz, 0, breaks ? 0.86f : 0.58f);
    Svf edge, wash;
    Rng r(take);
    edge.set(SR, r.range(3800, 4950), 0.74f);
    wash.set(SR, hz, 0.56f);
    for (size_t i = 0; i < x.size(); i++) {
        float t = (float)i / SR;
        float stick = edge.band(r.range(-1, 1)) * std::exp(-t / (breaks ? 0.012f : 0.007f));
        x[i] = fastTanh(2.3f * x[i] + wash.band(x[i]) + (breaks ? 0.94f : 0.62f) * stick);
    }
    return x;
}

// A dry rim and a short layer of wires make the two syncopations
// audible above the long sub bass in a dembow pattern.
std::vector<float> dembow(const KitSpec& k, uint64_t seed, uint64_t take) {
    Rng q(seed);
    auto x = snare(k, q, take);
    auto rim = tonal(1460, 815, 0.003f, 0.022f, 0.55f, take + 1);
    for (size_t i = 0; i < rim.size(); ++i)
        x[i] = fastTanh(1.2f * x[i] + 1.15f * rim[i]);
    return x;
}

// syn:factory:<seed> uses the regular drum lanes, with steel in the
// rim, clap and tom slots. 36 kick, 37 anvil, 38 snare and steel lid,
// 39 sheet, 41 barrel, 45 pipe, 50 wrench, 42/44/46 pneumatic hats.
// The crash (49), ride (51) and auxiliary percussion use the techno palette.
//
// Keep the low sine in parallel with a heavily overdriven
// beater and shell. The grit falls away before the pressure does.
std::vector<float> factoryKick(uint64_t seed) {
    Drum d(0.255f, seed);
    float phase = 0, hz = d.r.range(49, 53), slope = d.r.range(0.011f, 0.015f);
    Svf click, grit;
    click.set(SR, d.r.range(2050, 3150), 0.69f);
    grit.set(SR, 5800, 0.28f);
    for (int i = 0; i < d.n(); ++i) {
        float t = (float)i / SR, drop = std::exp(-t / slope);
        phase += 2 * kPi / SR * (hz + 180 * drop + 820 * std::exp(-t / 0.0015f));
        float body = std::sin(phase);
        float rasp = std::sin(3 * phase) + 0.82f * std::sin(8.7f * phase);
        float attack = click.band(d.r.range(-1, 1)) * std::exp(-t / 0.010f);
        float crush = fastTanh(3.9f * body + 5.2f * rasp * std::exp(-t / 0.076f) + 12 * attack);
        float env = std::exp(-std::max(0.f, t - 0.078f) / 0.034f);
        d.x[i] = std::min(t * 5000, 1.f) * env * (0.72f * body + grit.low(crush) + 1.15f * attack);
    }
    return d.x;
}

// Strike the same piece of metal at different points. Its inharmonic
// modes stay put across takes, but their weights and the rebound vary.
// Each triplet is frequency (Hz), amplitude and decay constant (ms).
struct Steel {
    int key;
    float level, seconds, bounceMs, rebound;
    struct Mode { float hz, amp, decay; } modes[10];
};
constexpr Steel factorySteel[] = {
    {37, 0.67f, 0.36f, 12, 0.13f, { // hammer on a thick anvil
        {320, .4f, 15}, {582, .5f, 22}, {903, .75f, 36}, {1322, .5f, 68}, {1836, .9f, 74},
        {2534, .55f, 71}, {3280, .7f, 54}, {3988, .45f, 36}, {5475, .5f, 22}, {7389, .3f, 11}}},
    {38, 1.f, 0.38f, 14, 0.3f, { // snare over a steel lid
        {288, .65f, 46}, {409, .75f, 70}, {605, .45f, 57}, {877, .7f, 54}, {1231, .6f, 65},
        {1492, .65f, 58}, {2031, .47f, 34}, {2670, .46f, 42}, {3305, .5f, 54}, {4711, .5f, 24}}},
    {39, 0.74f, 0.57f, 27, 0.57f, { // loose sheet rattling against its frame
        {179, .6f, 67}, {232, .55f, 56}, {366, .73f, 95}, {481, .65f, 122}, {716, .78f, 86},
        {921, .75f, 72}, {1141, .6f, 101}, {1678, .54f, 72}, {2934, .54f, 53}, {4276, .55f, 40}}},
    {41, 1.f, 0.61f, 21, 0.18f, { // empty oil drum
        {95, 1.2f, 115}, {137, .85f, 117}, {186, .62f, 62}, {246, .8f, 96}, {390, .5f, 79},
        {516, .4f, 99}, {733, .37f, 42}, {1100, .39f, 28}, {1630, .3f, 23}, {2307, .23f, 19}}},
    {45, 0.81f, 0.52f, 19, 0.14f, { // hollow pipe
        {208, .75f, 67}, {294, .95f, 98}, {570, .72f, 128}, {807, .58f, 89}, {1121, .36f, 61},
        {1542, .6f, 69}, {1911, .36f, 87}, {2697, .32f, 28}, {3730, .3f, 23}, {5428, .2f, 21}}},
    {50, 0.61f, 0.51f, 49, 0.43f, { // a wrench bouncing on the floor
        {491, .55f, 15}, {872, .46f, 37}, {1438, .84f, 106}, {1925, .52f, 77}, {2394, .69f, 61},
        {3188, .48f, 69}, {3868, .67f, 73}, {4678, .35f, 42}, {6242, .38f, 23}, {7583, .26f, 16}}}
};

// Short, hard reflections from the shop floor and walls. The same
// room also scatters the initial crack of the metal snare.
void shopFloor(Drum& d) {
    std::vector<float> wet(d.x.size(), 0.f);
    for (int delay : {523, 791, 1133, 1511}) {
        float lp = 0;
        for (int i = delay; i < d.n(); ++i) {
            lp += 0.58f * (d.x[i - delay] - lp);
            wet[i] += 0.19f * lp;
        }
    }
    for (int i = 0; i < d.n(); ++i) d.x[i] = fastTanh(d.x[i] + wet[i]);
}

std::vector<float> steelStrike(const Steel& s, uint64_t seed, uint64_t take) {
    Drum d(s.seconds, take);
    Rng tune(seed);
    float scale = tune.range(0.91f, 1.09f);
    // A damped resonator with a nearby, weaker mode produces a beating tail.
    auto ring = [&](float hz, float amp, float ms) {
        double w = 2 * kPi * hz / SR, radius = std::exp(-1000. / (ms * SR));
        double a = 2 * std::cos(w) * radius, b = radius * radius;
        double x = 0, y = -amp * std::sin(w);
        int n = std::min(d.n(), (int)(0.007f * ms * SR));
        for (int i = 0; i < n; ++i) {
            double v = a * x - b * y;
            d.x[i] += (float)v;
            y = x;
            x = v;
        }
    };
    for (auto& m : s.modes) {
        float hz = scale * m.hz * tune.range(0.985f, 1.015f);
        float amp = m.amp * d.r.range(0.68f, 1.26f) * (d.r.chance(0.5f) ? 1.f : -1.f);
        ring(hz, amp, m.decay);
        ring(hz + tune.range(4, 17), amp * d.r.range(-0.63f, 0.48f), m.decay * 0.82f);
        if (s.key == 39) { // many more short bending modes on the thin sheet
            for (int j = 0; j < 5; ++j)
                ring(hz * tune.range(1.05f, 1.85f), amp * d.r.range(-0.58f, 0.58f), m.decay * 0.78f);
        }
    }
    Svf blow, edge, scrape;
    blow.set(SR, s.key == 41 ? 320 : 905, 0.55f);
    edge.set(SR, d.r.range(2430, 4160), 0.65f);
    scrape.set(SR, s.key == 41 ? 895 : 1940, 0.57f);
    float rattle = s.key == 39 ? 0.73f : s.key == 38 ? 0.84f : s.key == 41 ? 0.6f : 0.32f;
    for (int i = 0; i < d.n(); ++i) {
        float t = (float)i / SR, w = d.r.range(-1, 1);
        float contact = (2 * blow.band(w) + edge.band(w)) * std::exp(-t / 0.013f);
        float shell = d.x[i] * (s.key == 38 ? 0.31f : 0.43f);
        float chatter = (2.6f * scrape.band(w) + w) * rattle * std::exp(-t / (s.seconds * 0.132f));
        d.x[i] = std::min(1.f, 7000 * t) * (shell + 1.58f * contact + chatter);
    }
    // The rebounding tool lands again at shorter intervals. Add the
    // impacts backwards so that only the original strike is copied.
    int gap = (int)(s.bounceMs * d.r.range(0.00087f, 0.00114f) * SR);
    for (int i = d.n() - 1; i >= gap; --i) {
        d.x[i] += s.rebound * d.x[i - gap];
        if (i >= gap * 3 / 2) d.x[i] += s.rebound * s.rebound * d.x[i - gap * 3 / 2];
    }
    if (s.key == 38) {
        auto wires = clubSnare(false, false, seed, take);
        float phase = 0;
        for (int i = 0; i < std::min(d.n(), (int)wires.size()); ++i) {
            float t = (float)i / SR;
            phase += 2 * kPi / SR * (159 * scale + 147 * std::exp(-t / 0.009f));
            d.x[i] += 1.32f * wires[i] + 2.f * std::sin(phase) * std::exp(-t / 0.057f);
        }
    }
    shopFloor(d);
    return d.x;
}

// 42 / 44 / 46: tight, pedal and open. A rattling valve vents into
// the cymbal wash, with a second short click as the valve closes.
std::vector<float> factoryHat(const KitSpec& k, float length, uint64_t seed, uint64_t take) {
    auto x = metal(k, length, take, seed, 8350, 0, 0.58f);
    Rng r(take);
    Svf valve, air;
    valve.set(SR, r.range(3300, 4750), 0.8f);
    air.set(SR, r.range(5100, 6200), 0.55f);
    for (size_t i = 0; i < x.size(); i++) {
        float t = (float)i / SR, w = r.range(-1, 1);
        float tick = std::exp(-t / 0.006f) + 0.42f * std::exp(-std::fabs(t - 1.24f * length) / 0.005f);
        float hiss = std::min(t * 90, 1.f) * std::exp(-t / length);
        x[i] = fastTanh(2.4f * x[i] + 1.2f * valve.band(w) * tick + 0.91f * air.band(w) * hiss);
    }
    return x;
}
}  // namespace

std::shared_ptr<Bank> renderKit(const std::string& name) {
    size_t c1 = name.find(':'), c2 = name.find(':', c1 + 1);
    std::string id = name.substr(c1 + 1, c2 == name.npos ? name.npos : c2 - c1 - 1);
    uint64_t seed = c2 == name.npos ? 1 : std::strtoull(name.c_str() + c2 + 1, nullptr, 10);
    // Keep the existing tom, clap and auxiliary percussion palettes.
    bool hard = id == "hardstyle";
    bool roller = id == "roller";
    bool breaks = roller || id == "breaks", factory = id == "factory", club = breaks || id == "warehouse" || factory || hard;
    std::string_view palette = !club ? std::string_view(id) : breaks ? "dnb" : "techno";
    const KitSpec* spec = nullptr;
    for (auto& k : kKits) if (palette == k.id) spec = &k;
    if (!spec) return nullptr;
    const KitSpec& k = *spec;
    // The performance changes, the drum tuning for a given song stays put.
    Rng r(combine(seed, hashStr(roller ? "breaks" : id == "two_step" ? "garage" : id)));
    auto b = std::make_shared<Bank>();
    b->name = name;
    b->sr = (int)SR;
    b->channels = 1;
    b->pcm.assign(64, 0);
    auto add = [&](int key, std::vector<std::vector<float>> takes, float level, uint8_t lo = 0, uint8_t hi = 127) {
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
            Zone z{(uint8_t)key, (uint8_t)key, lo, hi, (uint8_t)i, (uint8_t)takes.size(), (float)key, 0.35f / lvl * level, (uint32_t)b->pcm.size(), (uint32_t)x.size(), 0, 0};
            b->zones.push_back(z);
            for (float v : x) b->pcm.push_back((int16_t)std::lround(clampf(v, -1, 1) * 32000));
            b->pcm.insert(b->pcm.end(), 32, 0);
        }
    };
    uint64_t t = r.next();
    if (factory) {
        add(36, {factoryKick(t)}, 1.07f);
        for (auto& s : factorySteel) {
            uint64_t tune = combine(t, s.key);
            add(s.key, {steelStrike(s, tune, tune + 1), steelStrike(s, tune, tune + 2)}, s.level);
        }
    } else if (club) {
        if (hard) {
            add(36, {hardKick(30, t)}, 1);
            for (int key = 0; key < 12; ++key) add(84 + key, {hardKick(28 + key, t)}, .98f);
        } else add(36, {clubKick(breaks, t)}, 1);
        if (breaks) add(38, {clubSnare(true, true, t, t + 40), clubSnare(true, true, t, t + 41)}, 1, 0, 69);
        std::vector<std::vector<float>> takes;
        for (int i = 0; i < (breaks ? 4 : 2); ++i)
            takes.push_back(clubSnare(breaks, false, t, t + 10 + i));
        add(38, std::move(takes), 1, breaks ? 70 : 0);
        if (roller) {
            // Strike near the rim, then damp the drum head. Keep this
            // separate from the open strokes and rolls used in jungle.
            std::vector<std::vector<float>> tight;
            for (int i = 0; i < 4; ++i) {
                auto strike = clubSnare(true, false, t, t + 10 + i);
                strike.resize((size_t)(.156f * SR));
                Biquad body;
                body.peak(SR, 263.f, -3.4f, .74f);
                body.run(strike.data(), (int)strike.size(), 0);
                for (int j=0; j<(int)strike.size(); ++j)
                    strike[j] *= std::exp(-std::max(0.f,j/SR-.022f) * 28.f);
                tight.push_back(std::move(strike));
            }
            add(40, std::move(tight), .98f);
        }
    } else if (id == "dembow") {
        Rng q(t);
        add(36, {kick(k, q)}, 1);
        add(38, {dembow(k, t + 1, t + 10), dembow(k, t + 1, t + 12)}, 1);
    } else {
        Rng q(t);
        add(36, {kick(k, q)}, 1);
        std::vector<std::vector<float>> strokes;
        for (int i : {10,11,45,46}) {
            Rng head(t + 1);
            strokes.push_back(snare(k, head, t + i));
        }
        add(38, std::move(strokes), 1);
    }
    auto hands = [&](uint64_t take) {
        Rng q(t + 2);
        auto x = clap(k, q, take);
        if (id == "warehouse") {
            // The techno score uses a clap for its backbeat. Put a short
            // snare underneath the three hand strikes to carry the mids.
            auto shell = clubSnare(false, false, t, take + 30);
            for (size_t i = 0; i < std::min(x.size(), shell.size()); ++i)
                x[i] = fastTanh(x[i] * 1.5f + 0.57f * shell[i]);
        }
        return x;
    };
    if (!factory) add(39, {hands(t + 12), hands(t + 13), hands(t + 47), hands(t + 48)}, 0.91f);
    float hz = k.hatHz * r.range(0.9f, 1.1f), noise = 1.f - 0.6f * k.hatMetal;
    if (factory) {
        add(42, {factoryHat(k, 0.032f, t, t + 14), factoryHat(k, 0.024f, t, t + 15),
                 factoryHat(k, 0.036f, t, t + 16)}, 0.89f);
        add(44, {factoryHat(k, 0.018f, t, t + 17)}, 0.72f);
        add(46, {factoryHat(k, 0.132f, t, t + 18)}, 0.86f);
    } else if (club) {
        float len = breaks ? 0.022f : 0.037f;
        add(42, {clubHat(k, breaks, len, t, t + 14), clubHat(k, breaks, len * 0.82f, t, t + 15),
                 clubHat(k, breaks, len * 1.08f, t, t + 16)}, 1);
    } else {
        add(42, {metal(k, k.hatLen, t + 14, t, hz, 0, noise), metal(k, k.hatLen, t + 15, t, hz, 0, noise), metal(k, k.hatLen * 0.85f, t + 16, t, hz, 0, noise)}, 1);
    }
    if (!factory) {
        add(44, {metal(k, k.hatLen * 0.6f, t + 17, t, hz * 0.9f, 0, noise)}, 0.8f);
        if (club) add(46, {clubHat(k, breaks, breaks ? 0.113f : 0.163f, t, t + 18)}, 1);
        else add(46, {metal(k, k.openLen, t + 18, t, hz * 0.95f, 0, noise)}, 1);
    }
    add(49, {metal(k, 0.85f, t + 19, t + 5, hz * 0.62f, 0, 1.0f)}, 1);
    add(51, {metal(k, 0.50f, t + 20, t + 6, hz * 0.75f, 1, 0.35f), metal(k, 0.50f, t + 21, t + 6, hz * 0.75f, 1, 0.35f)}, 0.9f);
    if (!factory) {
        float tm = r.range(0.9f, 1.12f);
        add(41, {tonal(150 * tm, 82 * tm, 0.05f, 0.22f, 0.25f, t + 22)}, 1);
        add(45, {tonal(205 * tm, 112 * tm, 0.05f, 0.19f, 0.25f, t + 23)}, 1);
        add(50, {tonal(270 * tm, 150 * tm, 0.05f, 0.16f, 0.25f, t + 24)}, 1);
        add(37, {tonal(2000, 1680 * tm, 0.004f, 0.012f, 0.7f, t + 25)}, 1);
    }
    add(56, {cowbell(t + 26)}, 1);
    add(62, {tonal(400, 370, 0.02f, 0.06f, 0.2f, t + 27)}, 1);
    add(64, {tonal(240, 215, 0.02f, 0.09f, 0.2f, t + 28)}, 1);
    add(70, {shaker(t + 29, 0.045f), shaker(t + 30, 0.045f)}, 1);
    add(71, {shaker(t + 31, 0.06f)}, 0.85f);
    if (factory) add(54, {factoryHat(k, 0.34f, t, t + 32), factoryHat(k, 0.29f, t, t + 33)}, 0.72f);
    else add(54, {metal(k, 0.09f, t + 32, t + 9, 6400, 0, 0.9f)}, 0.9f);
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
    requestLocked(name, all[name]);
}
void BankStore::requestLocked(const std::string& name, Entry& e) {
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
void BankStore::prioritize(const std::vector<std::string>& names) {
    std::lock_guard l(m);
    needed = names;
    for (const auto& name : names) requestLocked(name, all[name]);
    // Only move queued jobs. A decoder or waiter may still own an older
    // request. Preserve the selection order and FIFO among all other jobs.
    auto next = queue.begin();
    for (const auto& name : names) {
        auto it = std::find(next, queue.end(), name);
        if (it == queue.end()) continue;
        std::rotate(next, it, it + 1);
        ++next;
    }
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
    std::unique_lock l(m);
    auto& e = all[name];
    requestLocked(name, e);
    // Another loader may trim the cache before this thread wakes up.
    // Pin the entry until the caller owns the returned shared pointer.
    ++e.waiters;
    done.wait(l, [&] { return !e.loading; });
    --e.waiters;
    return e.bank;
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
            if (!e.waiters && e.bank.use_count() == 1 && e.used < when &&
                std::find(needed.begin(), needed.end(), k) == needed.end()) when = e.used, oldest = k;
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
