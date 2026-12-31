#include "voice.h"
#include "singers.h"

namespace mg {

namespace {
constexpr int kStep = 16;  // frames between updates of envelopes, filters and pitch
constexpr float kDrift = .009f, kLate = .030f, kAcross = .006f;   // a performance: how far from the beat it looks for a way back, when it has to take one, and how far beyond the beat that leads, in seconds
constexpr float kSpeaks = 1.6f, kSings = .08f;            // semitones by which it may run faster or slower instead

inline float blep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}
inline float osc(int wave, float ph, float dt, float pw) {
    switch (wave) {
        case 0: return 2.f * ph - 1.f - blep(ph, dt);
        case 1: { float q = ph + 1.f - pw; if (q >= 1.f) q -= 1.f; return (ph < pw ? 1.f : -1.f) + blep(ph, dt) - blep(q, dt); }
        case 2: { float x = ph < 0.5f ? 4.f * ph - 1.f : 3.f - 4.f * ph; return x * 1.1f; }
        default: { float x = ph - 0.5f; float y = x * (16.f * std::fabs(x) - 8.f); return -(0.225f * (y * std::fabs(y) - y) + y); }
    }
}
// A block of a band-limited wave without branches, so that the compiler can do several samples at once. Every jump and
// every corner is spread over four samples by a cubic spline: what would fold back from above the range of hearing is
// tens of decibels weaker than with two samples, so high notes stay clean on good speakers.
inline float jump(float u) {        // what is left of a jump by one, this many samples away from it
    const float a = std::max(0.f, 2.f - u), b = std::max(0.f, 1.f - u), a2 = a * a, b2 = b * b;
    return (a2 * a2 - 4.f * b2 * b2) * (1.f / 24.f);
}
inline float corner(float u) {      // the same for a slope that changes by one in a sample
    const float a = std::max(0.f, 2.f - u), b = std::max(0.f, 1.f - u), a2 = a * a, b2 = b * b;
    return (a2 * a2 * a - 4.f * b2 * b2 * b) * (1.f / 120.f);
}
inline float wrap(float x) { return x - (float)(int)x; }
float oscBlock(int wave, float ph, float dt, float pw, float* out, int n) {
    const float inv = 1.f / dt;
    if (wave == 0) for (int i = 0; i < n; i++) { const float t = wrap(ph + dt * (float)i); out[i] = 2.f * (t + jump(t * inv) - jump((1.f - t) * inv)) - 1.f; }
    else if (wave == 1) for (int i = 0; i < n; i++) {
        const float t = wrap(ph + dt * (float)i), q = wrap(t + 1.f - pw);
        out[i] = (t < pw ? 1.f : -1.f) - 2.f * (jump(t * inv) - jump((1.f - t) * inv) - jump(q * inv) + jump((1.f - q) * inv));
    }
    else if (wave == 2) for (int i = 0; i < n; i++) {
        const float t = wrap(ph + dt * (float)i), half = std::fabs(t - .5f);
        out[i] = 1.1f * (1.f - 4.f * half + 8.f * dt * (corner((.5f - half) * inv) - corner(half * inv)));
    }
    else for (int i = 0; i < n; i++) out[i] = osc(wave, wrap(ph + dt * (float)i), dt, pw);
    return wrap(ph + dt * (float)n);
}
// The spline takes a little off the top. Three samples give it back.
inline void brighten(float* x, float* z, int n) {
    constexpr float side = -.104f, middle = 1.f - 2.f * side;
    float a = z[0], b = z[1];
    for (int i = 0; i < n; ++i) { const float c = x[i]; x[i] = side * (a + c) + middle * b; a = b, b = c; }
    z[0] = a, z[1] = b;
}
// Between two samples of a recording the curve is drawn from eight of them. Four made the top of the instruments that
// were recorded at a lower rate dull and left a hiss of mirrored overtones above it.
constexpr int kReach = 8;
struct Curve {
    static constexpr int Steps = 512;
    float t[Steps + 1][kReach];
    Curve() {
        auto bessel = [](double x) { double sum = 1, term = 1; for (int k = 1; k < 20; ++k) term *= x * x / (4. * k * k), sum += term; return sum; };
        for (int s = 0; s <= Steps; ++s) {
            double sum = 0, c[kReach];
            for (int k = 0; k < kReach; ++k) {
                const double x = k - (kReach / 2 - 1) - (double)s / Steps, w = x / (kReach / 2);
                c[k] = (std::fabs(x) < 1e-9 ? 1 : std::sin(kPi * x) / (kPi * x)) * (std::fabs(w) >= 1 ? 0 : bessel(5.2 * std::sqrt(1 - w * w)) / bessel(5.2));
                sum += c[k];
            }
            for (int k = 0; k < kReach; ++k) t[s][k] = (float)(c[k] / sum);
        }
    }
    // y is the sample before the wanted place, f how far behind it the place is
    template <int Channels> float at(const int16_t* y, float f) const {
        const float* c = t[(int)(f * Steps + .5f)];
        y -= (kReach / 2 - 1) * Channels;
        float s[4]{};
        for (int g = 0; g < kReach; g += 4) for (int j = 0; j < 4; ++j) s[j] += c[g + j] * (float)y[(g + j) * Channels];
        return (s[0] + s[1]) + (s[2] + s[3]);
    }
};
const Curve kCurve;
struct Sines {
    float t[2050];
    Sines() {
        for (int i = 0; i <= 2048; i++) t[i] = std::sin(2 * kPi * (float)i / 2048.f);
        t[2049] = t[2048]; // A tiny negative phase can round to 1 after wrapping.
    }
    float operator()(float ph) const { ph -= std::floor(ph); float x = ph * 2048.f; int i = (int)x; return lerp(t[i], t[i + 1], x - (float)i); }
};
const Sines kSin;
struct OrganWaves {  // tone wheels: octaves, fifths and the third turn at slightly different speeds, which makes the sound live
    float t[3][3][2049];                       // family, register, wave over two periods of the 16' pipe
    OrganWaves() {
        static const int h[9] = {1, 3, 2, 4, 6, 8, 10, 12, 16}, fam[9] = {0, 1, 0, 0, 1, 0, 2, 1, 0}, div[9] = {1, 3, 1, 1, 3, 1, 5, 3, 1};
        static const float a[9] = {0.80f, 0.62f, 1.0f, 0.50f, 0.20f, 0.20f, 0.07f, 0.07f, 0.12f}, ph[9] = {0, 1.1f, 2.0f, 0.6f, 2.9f, 1.7f, 0.4f, 2.2f, 1.3f};
        std::memset(t, 0, sizeof t);
        for (int o = 0; o < 3; o++) for (int k = 0; k < 9; k++) {
            if (h[k] > (16 >> o) + (o ? 2 : 0)) continue;
            for (int i = 0; i <= 2048; i++) { float x = 2 * kPi * (float)(h[k] / div[k] * i) / 2048.f + ph[k]; t[fam[k]][o][i] += a[k] * 0.36f * (std::sin(x) + 0.02f * std::sin(2 * x)); }
        }
    }
};
const OrganWaves kOrgan;
}  // namespace

void Voice::start(const Note& n, const Patch& patch, std::shared_ptr<Bank> b, uint32_t turn, int delay, float rate, uint64_t seed) {
    p = &patch;
    bank = std::move(b);
    main = colour = resonance = tail = {};
    vibrato = p->vib;
    pressure = colourHz = settle = 0;
    contact = palmLoss = palmCut = layerTravel = ringGain = low[0] = low[1] = 0;
    legato = n.legato;
    arc = n.arc;
    damping = false;
    rng = Rng(seed);
    sr = rate;
    channel = n.channel;
    outgoing = n.outgoing;
    key = (int)std::lround(n.key);
    base = n.key + n.bend;
    hz = midiToHz(base);
    mute = n.mute;
    vel = clamp01(n.vel);
    amp = dbToGain(-(1.f - vel) * p->dyn);
    slide = n.slide;
    slideTime = std::max(0.005f, n.slideTime);
    swell = n.swell;
    gate = gate0 = std::max<int64_t>(1, n.gate);
    wait = delay;
    stage = 0;
    t = 0;
    const float rise = std::max(p->a, n.rise);
    env = rise <= 0.0015f ? 1.f : 0.f;
    envStep = rise <= 0.0015f ? 0.f : (float)kStep / (rise * sr);
    relK = std::exp(-(float)kStep / (std::max(0.004f, p->r) * 0.32f * sr));
    fenv = 1;
    vph = rng.f();
    float a = (clampf(n.pan, -1, 1) + 1) * kPi * 0.25f;
    panL = std::cos(a) * 1.4142f;
    panR = std::sin(a) * 1.4142f;
    for (auto& f : f1) f = Svf();
    for (auto& f : f2) f = Svf();
    sieved = false;
    under = n.under, uph = heard[0] = heard[1] = 0;
    std::memset(crisp, 0, sizeof crisp); warmth = {};
    lowCut = Biquad();
    if (n.thin > 0) lowCut.highpass(sr, n.thin, 0.62f);
    mould.start(n.shape, n.steady, sr);
    for (auto& q : fm3) for (auto& f : q) f = Svf();
    n1 = n2 = 0;
    level = amp;
    if (p->kind == Kind::Sample) {
        if (bank) startSample(turn, n.nail);
        if (!main.zone) { finish(); return; }
    } else if (p->kind == Kind::Words) {
        if (!bank) { finish(); return; }
        head = beat = n.tape;
        pace = n.pace;
        crowd = n.crowd;
        amp *= dbToGain(n.loud);
        goal = amp;
        cross = 1;
        calm = 0;
        base = n.bend, spoken = n.spoken;
        lean = ease();
        block = n.block, minor = n.minor, parts = n.parts, along = n.choir;
        for (auto& x : mates) x = Mate();
    } else {
        int u = clampf((float)p->uni, 1, 7);
        for (int i = 0; i < u; i++) {
            float x = u == 1 ? 0.f : 2.f * (float)i / (float)(u - 1) - 1.f;
            det[i] = (x + 0.12f * rng.range(-1, 1) * (u > 1)) * p->spread;
            pan[i] = u == 1 ? 0.f : ((i & 1) ? 1.f : -1.f) * (0.35f + 0.6f * std::fabs(x));
            ph[i] = p->mono && u == 1 ? 0.f : rng.f();
            ph2[i] = p->mono && u == 1 ? 0.f : rng.f();
        }
        sph = 0;
        if (p->kind == Kind::Fm || p->kind == Kind::Organ) for (float& x : ph) x = p->kind == Kind::Fm ? 0.f : rng.f();
        if (p->kind == Kind::Pluck) {
            float period = sr / midiToHz(base);
            int len = (int)period + 4;
            ks.assign(4096, 0.f);
            ksW = 0; ksLp = ksDc = ksDcx = 0;
            float lp = 0, bright = 0.25f + 0.7f * vel;
            std::vector<float> ex((size_t)len);
            for (float& x : ex) { lp += bright * (rng.range(-1, 1) - lp); x = lp; }
            int pick = std::max(1, len / 7);
            for (int i = 0; i < len; i++) { ks[(size_t)ksW] = 0.9f * (ex[(size_t)i] - ex[(size_t)((i + pick) % len)]); ksW = (ksW + 1) & 4095; }
        }
    }
    active = true;
}

// The start of a recorded attack can be well ahead of its audible
// pitch. Let a tied note run up to that pitch change, but never extend
// the gate through a written rest or restart a released voice.
void Voice::handoff(float seconds, float overlap) {
    if (overlap <= 0 || released()) {
        release(seconds);
        return;
    }
    gate = std::min(gate, std::max<int64_t>(1, (int64_t)(overlap * sr)));
    relK = std::exp(-(float)kStep / (std::max(0.004f, seconds) * 0.32f * sr));
}

void Voice::release(float seconds) {
    if (stage == 2) return;
    stage = 2;
    if (tail.zone) {
        // A key coming up or a player's hand leaving a string. Voice
        // stealing, a skip or a new articulation shouldn't fire it too.
        if (seconds >= 0 || t <= 0.01f) tail = {};
        else tail.gain *= std::exp(-t * 0.76f) * (1.f - 0.65f * mute);
    }
    if (seconds >= 0) relK = std::exp(-(float)kStep / (std::max(0.004f, seconds) * 0.32f * sr));
}

void Voice::retire() {
    // Drop a delayed attack that has not sounded yet. Let playing notes fade,
    // including slow releases, without lengthening a shorter natural release.
    if (t == 0) { finish(); return; }
    if (stage != 2) tail = {};
    damping = true;
    stage = 2;
    relK = std::min(relK, std::exp(-(float)kStep / (0.025f * sr)));
}

void Voice::finish() {
    active = false;
    main = colour = resonance = tail = {};
    bank.reset(); // an idle voice must not keep an old sample bank in the cache
}

// A note that starts between two steps begins or ends its first block with a shorter one. That one may only do its share:
// a whole step of the attack within a sample or two is a tick in front of the tone.
float Voice::envelope(int n) {
    const float part = (float)n / kStep;
    if (stage == 0) { env += (envStep > 0 ? envStep : 1.f) * part; if (env > .9999f) { env = 1.f; stage = 1; } }
    else if (stage == 1) { if (p->s < 1.f) env += (p->s - env) * (1.f - std::exp(-(float)n / (p->d * 0.4f * sr))); }
    else env *= n == kStep ? relK : std::pow(relK, part);
    if (p->kind != Kind::Sample)
        fenv += (p->fs - fenv) * (1.f - std::exp(-(float)n / (p->fd * sr)));
    float e = env;
    if (swell != 0) {
        float x = clamp01(1.f - (float)gate / (float)gate0);
        e *= swell > 0 ? lerp(1.f - 0.75f * swell, 1.f, x * x * (3 - 2 * x)) : lerp(1.f, 1.f + 0.75f * swell, x);
    }
    if (arc > 0) {
        float x = clamp01(1.f - (float)gate / (float)gate0);
        // Keep a full centre and taper into the next bow change. At
        // release, keep the final gain through the tail.
        float d = x - 0.44f;
        e *= 1.f - arc * 1.4f * d * d;
    }
    return e;
}

void Voice::render(float* L, float* R, int n, float cutMacro) {
    if (!active) return;
    int at = 0;
    if (wait > 0) { int w = std::min(wait, n); wait -= w; at = w; if (at >= n) return; }
    macro = cutMacro;
    float peak = 0;
    while (at < n && active) {
        int m = std::min(kStep, n - at);
        float before = env;
        float s = slide != 0 ? slide * std::exp(-t / (slideTime * 0.4f)) : 0.f;
        float v = 0;
        if (vibrato > 0 && t > p->vibDelay) v = vibrato * std::min(1.f, (t - p->vibDelay) * 2.5f) * std::sin(2 * kPi * (vph + t * p->vibHz));
        if (pressure > 0) {
            // The player finds the centre of a note, then holds it with
            // the same slow movement that shapes the upper partials.
            float start = std::max(0.f, 1.f - t * 9.f);
            v += settle * start * start + 0.036f * pressure * kSin(vph + 1.71f * t);
        }
        if (slide != 0 || pressure > 0 || vibrato > 0) hz = midiToHz(base + s + v);
        float ownL[kStep]{}, ownR[kStep]{};
        float* l = under > 0 ? ownL : L + at;
        float* r = under > 0 ? ownR : R + at;
        switch (p->kind) {
            case Kind::Sample: sample(l, r, m); break;
            case Kind::Analog: analog(l, r, m); break;
            case Kind::Fm: fm(l, r, m); break;
            case Kind::Pluck: pluck(l, r, m); break;
            case Kind::Organ: organ(l, r, m); break;
            case Kind::Chop: vocalCut(l, r, m); break;
            case Kind::Choir: choir(l, r, m); break;
            case Kind::Words: perform(l, r, m); break;
            default: effect(l, r, m); break;
        }
        if (under > 0) deepen(l, r, L + at, R + at, m);
        peak = std::max(peak, before);
        t += (float)m / sr;
        at += m;
        if (stage != 2) { gate -= m; if (gate <= 0) release(); }
        if ((stage == 2 || (stage >= 1 && p->s <= 0.f)) && env < 0.0006f && !tail.zone) finish();
    }
    level = peak * amp;
}

// A bass that plays high has no foundation. A soft sine goes with it an octave lower, as loud and as long as the tone itself.
// What is deep already stays alone, below that a speaker only shakes.
void Voice::deepen(const float* l, const float* r, float* L, float* R, int n) {
    const float high = clamp01((hz - 50) / 16), loud = under * high * high * (3 - 2 * high) * 1.57f, k = 1.f - std::exp(-1.f / (0.009f * sr)), dt = .5f * hz / sr;
    for (int i = 0; i < n; ++i) {
        heard[0] += k * (std::fabs(.5f * (l[i] + r[i])) - heard[0]);
        heard[1] += k * (heard[0] - heard[1]);
        const float deep = kSin(uph) * heard[1] * loud;
        uph = wrap(uph + dt);
        L[i] += l[i] + deep;
        R[i] += r[i] + deep;
    }
}

// A performance across the bar line. The band may have changed its pace, the words go on.
bool Voice::goesOn(const Note& n, int delay) const {
    return !released() && key == (int)std::lround(n.key) && std::fabs(beat - (n.tape - delay * n.pace)) < .12 * bank->sr;
}
void Voice::follow(const Note& n, int delay) {
    beat = n.tape - delay * n.pace;
    pace = n.pace;
    spoken = n.spoken;
    crowd = n.crowd;
    block = n.block, minor = n.minor, parts = n.parts, along = n.choir;
    goal = dbToGain(n.loud - (1.f - clamp01(n.vel)) * p->dyn);
    gate = n.gate + delay;
    gate0 = std::max(gate0, gate);
}

// Whoever speaks has no tune to keep. With a faster band he runs a little faster and higher, as on a record that somebody
// speeds up, and nothing has to be cut out of his words. A singer can only do so by less than anybody hears.
float Voice::ease() const {
    const float most = spoken ? kSpeaks : kSings;
    return clampf(12.f * std::log2((float)(pace * sr / bank->sr)) - base, -most, most);
}

// Around another place in the recording the frame from which it goes on just like it does here.
int Voice::alike(int from, int goal, int reach, float& likeness) const {
    const int width = (int)(.012f * (float)bank->sr), size = (int)(bank->pcm.size() / (size_t)bank->channels) - 8;
    likeness = 1;
    if (from < 1 || from + width >= size || goal - reach < 3 || goal + reach + width >= size) return goal;
    const int16_t* d = bank->pcm.data();
    auto wave = [d](int i) { return (float)d[i] - .7f * (float)d[i - 1]; };        // the vowel counts as much as the tone under it
    auto same = [&](int at, int step) {
        float both = 0, power = 0;
        for (int i = 0; i < width; i += step) { const float x = wave(at + i); both += wave(from + i) * x; power += x * x; }
        return both / std::sqrt(power + 1e4f);
    };
    float power = 0;
    for (int i = 0; i < width; i += 3) { const float x = wave(from + i); power += x * x; }
    if (power <= 2.5e3f * (float)width / 3) return goal;       // in a pause there is nothing to match
    const float whole = 1 / std::sqrt(power + 1e4f);
    float best = -9;
    int to = goal;
    for (int k = -reach; k <= reach; k += 3) {
        const float x = same(goal + k, 3) * whole, y = x - .12f * std::fabs((float)k) / (float)reach;
        if (y > best) best = y, likeness = x, to = goal + k;
    }
    const int middle = to;
    best = -1e30f;
    for (int k = middle - 2; k <= middle + 2; ++k) if (const float x = same(k, 1); x > best) best = x, to = k;
    return to;
}

// On the way from one place to another what does not look the same loses power. So much louder it has to be there.
inline float across(float x, float kin) { return 1.f / std::sqrt(1.f - 2.f * x * (1.f - x) * (1.f - kin)); }

// Whether a consonant strikes between two places. Whoever jumps over it swallows it, whoever goes back says it twice.
// It is brighter than anything in the period of the voice before it.
bool Voice::strikes(int from, int to) const {
    constexpr int kPast = 8;
    const int part = bank->sr / 650, size = (int)(bank->pcm.size() / (size_t)bank->channels) - 8, first = std::min(from, to) - kPast * part, last = std::max(from, to) + part;
    if (first < 1 || last + part >= size) return false;
    const int16_t* d = bank->pcm.data();
    float past[kPast]{};
    for (int at = first, k = 0; at < last; at += part, ++k) {
        float power = 40.f * (float)part;
        for (int i = 0; i < part; ++i) { const float x = (float)(d[at + i] - d[at + i - 1]); power += x * x; }
        float loudest = 0;
        for (int i = 2; i <= kPast; ++i) loudest = std::max(loudest, past[(k + kPast - i) % kPast]);
        if (k >= kPast && power > 1600.f * (float)part && power > 5.f * loudest) return true;
        past[k % kPast] = power;
    }
    return false;
}

// It plays at its own speed. Once the beat of the band has moved away from it, it goes on from a place on the other side of
// the beat where the wave looks the same, a few periods of the voice further, so nobody notices. It waits for a vowel or
// a breath to do so: the later it gets, the less it can choose.
void Voice::keepUp() {
    const double off = head - beat;
    const float rate = (float)bank->sr, late = (float)std::fabs(off) / rate;
    if (cross < 1 || late < kDrift) return;
    if (calm > 0) { --calm; return; }
    float likeness;
    const int from = (int)head, to = alike(from, (int)(beat - std::copysign(kAcross * rate, off)), (int)(.009f * rate), likeness);
    const float time = (late - kDrift) / (kLate - kDrift);
    if (time < 1 && (likeness < .97f - .4f * time * time || strikes(from, to))) { calm = 6; return; }
    before = head;
    head = to + (head - from);
    cross = 0;
    kin = std::max(0.f, likeness);
}

inline float Voice::tape(double at) const {
    const int16_t* d = bank->pcm.data();
    const size_t channels = (size_t)bank->channels;
    if (at < kReach || at >= (double)(bank->pcm.size() / channels) - kReach) return 0.f;
    const size_t k = (size_t)at;
    const float f = (float)(at - (double)k);
    return channels == 2 ? kCurve.at<2>(d + 2 * k, f) : kCurve.at<1>(d + k, f);
}

// The people beside the singer, one a third above, the other one below, both a little late and further from the microphone.
// They are the same recording read faster or slower, which time and again goes back to where the tune is by now.
void Voice::singAlong(float* L, float* R, int n, double lead, double step, float gain, float ramp) {
    const float rate = (float)bank->sr, fade = 1.f / (.010f * sr), glide = 1.f - std::exp(-(float)n / (.018f * sr)), near = 1.f - std::exp(-(float)n / (.05f * sr));
    const float dull = 1.f - std::exp(-2 * kPi * 5200.f / sr);
    for (int m = 0; m < 2; ++m) {
        Mate& x = mates[m];
        const float goal = block && parts >> m & 1 ? along : 0.f;
        if (goal <= 0 && x.gain < 1e-4f) { x = Mate(); continue; }
        const double place = lead - (m ? .021 : .013) * rate;
        if (block) if (const int now = (int)std::floor((place + .02 * rate - block->start) / block->beat * 4); now != x.place) {
            x.want = std::exp2((float)harmonyAt(*block, now, minor, !m) / 12);
            if (x.place == -1000) x.head = place, x.ratio = x.want;
            x.place = now;
        }
        x.ratio += (x.want - x.ratio) * glide;
        const double off = x.head - place, far = .0065 * rate;
        if (x.cross >= 1 && std::fabs(off) > far && --x.calm < 0) {
            float likeness;
            const int from = (int)x.head, to = alike(from, (int)(place - std::copysign(far, off) * (x.ratio == 1 ? 0 : 1)), (int)(.0075f * rate), likeness);
            const float time = (float)(std::fabs(off) / far - 1) / 2.4f;
            if (time < 1 && (likeness < .97f - .4f * time * time || strikes(from, to))) x.calm = 5;
            else x.before = x.head, x.head = to + (x.head - from), x.cross = 0, x.calm = 0, x.kin = std::max(0.f, likeness);
        }
        const double pace = step * x.ratio;
        const float g0 = x.gain;
        x.gain += (goal - x.gain) * near;
        const float left = m ? .5f : 1.f, right = m ? 1.f : .5f;
        float loud = gain;
        for (int i = 0; i < n; ++i) {
            float y;
            if (x.cross < 1) {
                const float w = .5f - .5f * kSin(.25f + .5f * x.cross);
                y = lerp(tape(x.before), tape(x.head), w) * across(w, x.kin);
                x.before += pace, x.cross += fade;
            } else y = tape(x.head);
            x.dull += dull * (y * loud * (g0 + (x.gain - g0) * (float)i / (float)n) - x.dull);
            L[i] += left * x.dull, R[i] += right * x.dull;
            x.head += pace, loud += ramp;
        }
    }
}

void Voice::perform(float* L, float* R, int n) {
    keepUp();
    lean += (ease() - lean) * (float)n / (.15f * sr);
    const double step = bank->sr / (double)sr * std::exp2((double)(base + lean) / 12);
    const float fade = 1.f / (.010f * sr), left = .0132f * (float)bank->sr, right = .0207f * (float)bank->sr;
    const float e0 = n1 > 0 ? n1 : env, e1 = envelope(n);
    n1 = std::max(e1, 1e-9f);
    float gain = amp * e0 / 32768.f;
    amp += (goal - amp) * .02f;
    const float ramp = (amp * e1 / 32768.f - gain) / (float)n;
    if (parts || mates[0].gain > 0 || mates[1].gain > 0) singAlong(L, R, n, head, step, gain, ramp);
    for (int i = 0; i < n; ++i) {
        const float x = cross < 1 ? .5f - .5f * kSin(.25f + .5f * cross) : 1.f;
        const float even = cross < 1 ? across(x, kin) : 1.f;
        auto heard = [&](float late) { return cross < 1 ? even * lerp(tape(before - late), tape(head - late), x) : tape(head - late); };
        const float centre = heard(0) * gain;
        L[i] += centre, R[i] += centre;
        if (crowd > 0) L[i] += crowd * gain * heard(left), R[i] += crowd * gain * heard(right);
        if (cross < 1) before += step, cross += fade;
        head += step, beat += pace, gain += ramp;
    }
}

void Voice::Take::open(const Zone& z, float scale, float amount) {
    zone = &z;
    pos = z.start;
    end = pos + (z.loopLen ? z.loop + z.loopLen : z.len - 3);
    gain = amount * z.gain / 32768.f;
    rate = scale / midiToHz(z.root);
}

// Engine schedules the same pre-roll for all notes in a section. Trim
// only the excess of slow attacks, allowing some natural ensemble spread.
// The measured onset is in source frames, so compensate for transposition.
void Voice::alignAttack(Take& take) {
    const Zone& z = *take.zone;
    if (!z.onset) return;
    const float lead = sr * (bank->lead + .006f) * hz * take.rate;
    const float trim = std::min(z.onset - lead, .068f * bank->sr);
    if (trim > 0) take.pos += std::min<double>(trim, take.end - take.pos - 1);
}

void Voice::startSample(uint32_t turn, float nail) {
    int velocity = (int)std::lround(vel * 127.f);
    auto z = bank->find(key, velocity, turn);
    if (!z) return;
    const float scale = (float)bank->sr / sr;
    const std::string_view family = p->fam;
    const bool wind = family == "sax" || family == "wind" || family == "brass";
    const bool sustained = wind || family == "strings" || bank->name == "contrabass" || bank->name == "strings";
    const bool liveKit = (family == "drums" || family == "perc") && bank->name.starts_with("kit_");
    if (liveKit && z->rrN >= 3 && turn >= z->rrN) {
        // A straight rotation locks each recorded hit to the same
        // subdivision of a four-beat loop. Advance the starting take
        // after every group, keeping all takes and no adjacent repeats.
        if (auto alt = bank->find(key, velocity, turn + turn / z->rrN)) z = alt;
    }
    // A single recording per key on a wind or a solo string can repeat
    // the same tongue/bow noise verbatim. Borrow the neighbouring take
    // at its original dynamic, transposing back by at most two semitones.
    // No stretching across a register gap or between articulations.
    int takeKey = key;
    if (sustained && z->loopLen && z->rrN == 1 && (turn % 3 != 0)) {
        int direction = turn % 3 == 1 ? 1 : -1;
        int other = direction > 0 ? z->keyHi + 1 : z->keyLo - 1;
        auto alt = bank->find(other, velocity, turn);
        if (alt && alt->loopLen && alt->start != z->start &&
            velocity >= alt->velLo && velocity <= alt->velHi &&
            std::fabs(alt->root - key) <= 2.1f &&
            alt->gain >= 0.5f * z->gain && alt->gain <= 2.f * z->gain) {
            z = alt;
            takeKey = other;
        }
    }
    main.open(*z, scale, 1);
    alignAttack(main);
    // Reinforce or soften the high-frequency component of the recorded
    // attack only. Keep the two microphones and the natural room tail.
    auto touch = [&](float amount, float seconds, float frequency) {
        contact = amount;
        contactTime = seconds;
        contactK = 1.f - std::exp(-2.f * kPi * frequency / sr);
    };
    if (family == "drums" || family == "perc") {
        // Stick contact is short even when a cymbal rings out for seconds.
        // Closing the hi-hat can still choke it early (Engine::start).
        if (liveKit) {
            if (bank->name == "kit_rock") {
                if (key == 35 || key == 36) touch(1.05f * vel, .036f, 1150);
                if (key == 38 || key == 40) {
                    touch(.44f * clamp01((vel - .48f) * 2.f), .042f, 1700);
                    ringGain = .23f * clamp01((vel - .52f) * 3.f);
                    ringTime = .154f;
                }
                if (key == 46 || key == 47 || key == 49 || key == 51 || key == 57 || key == 59) {
                    ringGain = .16f * vel;
                    ringTime = .48f;
                }
                if (key == 41 || key == 43 || key == 45 || key == 48 || key == 50)
                    touch(.46f * vel, .027f, 970);
            }
            // Softer strokes lose stick noise while the body of the drum
            // is still audible. Leave the hard rim and crash transients
            // alone. Do not mix two attacks from different recordings.
            if (key == 38 || key == 40 || key == 42 || key == 44 || key == 51) {
                const float open = clamp01((vel - 0.30f) / (key == 38 || key == 40 ? 0.38f : 0.53f));
                colourHz = lerp(key == 38 || key == 40 ? 3900.f : 6400.f, 16700.f, open);
                if (open >= 1.f) colourHz = 0;
            }
            float ring = 0;
            if (key == 36 && (bank->name == "kit_loud" || bank->name == "kit_studio")) ring = .19f;
            switch (key) {
            case 49: case 57: ring = 3.f; break;
            case 51: case 53: case 59: ring = 1.8f; break;
            case 46: ring = 1.3f; break;
            case 47: ring = 0.58f; break;
            case 41: case 43: case 45: case 48: case 50: ring = 0.9f; break;
            case 38: case 40: {
                // A harder stroke briefly pulls the skin tighter. Vary the
                // point of contact across successive strokes in each layer.
                constexpr float cents[] = {-4, 6, 1, -7, 3};
                main.rate *= std::exp2((cents[z->rr % 5] + 15.f * (vel - 0.78f) +
                                        rng.range(-2.5f, 2.5f)) / 1200.f);
                ring = swell < 0.f ? 0.09f : 0.43f;
                break;
            }
            }
            // The sweep is one continuous brush gesture between beats.
            if (key == 39 && bank->name == "kit_brush") gate *= 2;
            gate = gate0 = std::max(gate, (int64_t)(ring * sr));
        }
        return;
    }
    if (auto noise = bank->find(key, velocity, turn, Articulation::Release))
        tail.open(*noise, scale, 1.f);
    const bool electric = bank->name == "gtr_di";
    if (electric) {
        const float pick = (1.f - legato) * (.25f + .62f * vel);
        touch(pick * (p->amp > .4f ? 1.18f : .65f), .031f, 1350);
        if (mute > 0) {
            // A resting palm leaves a sharp initial click but quickly
            // kills the upper modes. Strong chugs stop well before a
            // second picked note, even through the high-gain amplifier.
            palmLoss = mute * (6.f + 13.f * mute);
            palmCut = lerp(4100.f, 530.f + 410.f * vel, mute);
            if (!slide) {
                slide = mute * vel * .16f;
                slideTime = .057f;
            }
        }
    } else if (std::string_view(p->id) == "bass_pick") {
        touch((1.f - legato) * (.58f + .92f * vel), .050f, 680);
    } else if (nail > 0 && bank->name == "gtr_nylon") {
        // The finger pad releases the string first. The nail gives a
        // short bright contact, especially on the outward fan. Use the
        // actual recorded transient and let the body ring unchanged.
        touch(3.15f * nail * (1.f - legato), .152f, 990.f);
        if (!slide && legato < .2f) {
            slide = (.10f + .12f * vel) * nail;
            slideTime = .044f;
        }
    } else if (bank->name == "gtr_nylon" || bank->name == "harpsi") {
        // These sets have a single velocity layer. Keep a plucked
        // harpsichord less sensitive to touch than a nylon string.
        const float strength = bank->name == "gtr_nylon" ? 1.15f : .35f;
        touch(strength * (vel - .55f - .28f * legato), .081f, 1420);
    }
    if (mute > 0) {
        if (auto pick = bank->find(key, velocity, turn, Articulation::Mute)) {
            float shift = clampf(key - pick->root, -2, 2);
            colour.open(*pick, scale, 0.38f * mute);
            colour.rate = scale * std::exp2(shift / 12.f) / midiToHz(base);
        }
        return;
    }
    const bool piano = family == "piano";
    if (sustained) {
        // The player is already on the recording. Keep extra vibrato out
        // of short articulations and vary the pressure over longer ones.
        vibrato *= 0.28f * clamp01(((float)gate / sr - 0.24f) / 0.43f);
        if (arc > 0) arc *= 0.94f + 0.24f * vph;
        if (z->loopLen) {
            // The recording already has its own bow attack. Do not mask
            // it with a second full-length fade on short, accented bows.
            if (envStep > 0) {
                float shortNote = clamp01((.37f - (float)gate / sr) * 4.f);
                envStep *= 1.f + shortNote * (1.f - legato) * (.35f + .9f * vel);
            }
            pressure = (p->mono ? 0.94f : 0.61f) * rng.range(0.78f, 1.05f);
            settle = (wind ? -0.068f : -0.052f) * pressure * rng.range(-0.45f, 1.22f);
            colourHz = (family == "sax" ? 6400.f : wind ? 8300.f : 10200.f) *
                       (0.32f + vel * vel) * rng.range(0.9f, 1.1f);
        }
    }
    if (piano) {
        // A held chord leaves the strings free to resonate. Give short
        // detached notes only a hint of that recorded sound.
        if (auto ring = bank->find(key, velocity, turn, Articulation::Resonance)) {
            float open = clamp01(((float)gate / sr - 0.18f) / 0.72f);
            resonance.open(*ring, scale, 0.2f + 0.8f * open);
        }
        // Higher strings lose less energy to the damper. At the top of
        // the keyboard they can ring freely after the key is released.
        float release = p->r * (1.f + 0.48f * clamp01((base - 60) / 22));
        if (key >= 88) release = std::max(release, 0.85f);
        relK = std::exp(-kStep / (release * 0.32f * sr));
    }

    // Only overlap neighbouring layers near the boundary. This keeps
    // the attack of a single player across the rest of the velocity range.
    if (!piano && !sustained && family != "keys") return;
    const float v = vel * 127.f;
    const bool up = v > (z->velLo + z->velHi) * 0.5f;
    const int next = up ? z->velHi + 1 : z->velLo - 1;
    const float edge = next + (up ? -0.5f : 0.5f);
    // Let held sections move between softer and stronger recordings
    // during the stroke. Single players keep one bow or breath, to avoid
    // doubling the soloist. An accent or short stab is still one attack.
    const bool section = z->loopLen && !p->mono && sustained && gate > .35f * sr;
    const float travel = section ? std::min(13.f, std::abs(swell) * 29.f) : 0;
    const float width = 6.f;
    if (next < 0 || next > 127 || std::fabs(v - edge) >= width + (up ? 0 : travel)) return;
    const auto adj = bank->find(takeKey, next, turn);
    if (!adj || adj->start == z->start || std::fabs(adj->root - z->root) > 2.2f) return;
    if (travel > 0 && adj->loopLen) {
        layer = .5f * (1 - std::fabs(v - edge) / width);
        layerTravel = (up ? -.5f : .5f) * travel / width;
        colour.open(*adj, scale, 1);
        alignAttack(colour);
        return;
    }
    float x = 0.5f * (1 - std::fabs(v - edge) / width);
    float a = std::cos(x * kPi * 0.5f), b = std::sin(x * kPi * 0.5f);
    // Phase-aligned piano strikes share some energy. Reduce the gain
    // bump in the overlap without reducing the level of unrelated takes.
    if (piano) {
        float aa = 0, ab = 0, bb = 0;
        uint32_t end = std::min({(uint32_t)(bank->sr / 6), z->len, adj->len});
        for (uint32_t i = 0; i < end; i += 29) {
            float l = bank->pcm[(z->start + i) * bank->channels];
            float r = bank->pcm[(adj->start + i) * bank->channels];
            aa += l * l; ab += l * r; bb += r * r;
        }
        float rho = clampf(ab / std::sqrt(1 + aa * bb), -0.25f, 1.f);
        float norm = 1.f / std::sqrt(1 + 2 * a * b * rho);
        a *= norm;
        b *= norm;
    }
    main.gain *= a;
    colour.open(*adj, scale, b);
    alignAttack(colour);
}

void Voice::Take::read(const Bank& data, float* left, float* right, int frames, float frequency) {
    if (!zone) return;
    const int16_t* d = data.pcm.data();
    const int channels = data.channels;
    const size_t total = data.pcm.size() / (size_t)channels;
    double step = (double)frequency * rate;
    if (pos >= zone->start + kReach / 2 && pos + (frames + 1) * step < end && end + kReach < (double)total) {
        // Far from both ends there is nothing to watch.
        double at = pos;
        if (channels == 2) for (int i = 0; i < frames; ++i, at += step) {
            const int k = (int)at;
            const float f = (float)(at - k);
            left[i] += gain * kCurve.at<2>(d + 2 * k, f), right[i] += gain * kCurve.at<2>(d + 2 * k + 1, f);
        }
        else for (int i = 0; i < frames; ++i, at += step) { const int k = (int)at; left[i] += gain * kCurve.at<1>(d + k, (float)(at - k)); }
        pos = at;
        return;
    }
    for (int i = 0; i < frames; ++i) {
        if (pos >= end) {
            if (!zone->loopLen) { zone = nullptr; break; }
            do pos -= zone->loopLen; while (pos >= end);
        }
        const size_t k = (size_t)pos;
        const float f = (float)(pos - (double)k);
        const int16_t* y = d + k * channels;
        int16_t edge[2 * kReach];
        if (k < zone->start + kReach / 2 - 1 || k + kReach / 2 >= total) {
            // Nothing before the first sample and behind the last one.
            for (int j = 0; j < kReach; ++j) for (int c = 0; c < channels; ++c) {
                const ptrdiff_t at = (ptrdiff_t)k + j - (kReach / 2 - 1);
                edge[j * channels + c] = at < (ptrdiff_t)zone->start || at >= (ptrdiff_t)total ? 0 : d[at * channels + c];
            }
            y = edge + (kReach / 2 - 1) * channels;
        }
        if (channels == 2) left[i] += gain * kCurve.at<2>(y, f), right[i] += gain * kCurve.at<2>(y + 1, f);
        else left[i] += gain * kCurve.at<1>(y, f);
        pos += step;
    }
}

void Voice::sample(float* L, float* R, int n) {
    float left[kStep]{}, right[kStep]{};
    if (layerTravel != 0 && main.zone && colour.zone) {
        float progress = clamp01(1.f - (float)gate / (float)gate0);
        float quiet = swell > 0 ? 1.f - progress : progress;
        quiet = quiet * quiet * (3.f - 2.f * quiet);
        float angle = .25f * clamp01(layer + quiet * layerTravel);
        // The silent take also advances, so opening the second layer
        // in mid-phrase never retriggers its recorded attack.
        main.gain = kSin(.25f - angle) * (main.zone->gain / 32768.f);
        colour.gain = kSin(angle) * (colour.zone->gain / 32768.f);
    }
    main.read(*bank, left, right, n, hz);
    colour.read(*bank, left, right, n, hz);
    resonance.read(*bank, left, right, n, hz);
    lowCut.run(left, right, n);
    const bool stereo = bank->channels == 2;
    if (mould.shape) mould.run(left, stereo ? right : nullptr, n, t + (float)n / sr);
    if (contact != 0 && t < contactTime) {
        const float x = 1.f - t / contactTime;
        for (int c = 0; c < bank->channels; ++c) {
            float* y = c ? right : left;
            float lp = low[c];
            for (int i = 0; i < n; ++i) {
                lp += contactK * (y[i] - lp);
                y[i] += (contact * x * x) * (y[i] - lp);
            }
            low[c] = lp;
        }
    }
    float from = n1 > 0 ? n1 : env;
    float to = envelope(n);
    n1 = std::max(to, 1e-9f);
    if (ringGain > 0 && t < ringTime) {
        // Bring the skin and open cymbal wash forward after the stick,
        // preserving the sharp peak, the choke and the end of the room tail.
        auto body = [&](float time) {
            float x = clamp01(time / ringTime);
            return 1.f + ringGain * clamp01((x - .065f) * 11.f) * (1.f - x);
        };
        from *= body(t);
        to *= body(t + (float)n / sr);
    }
    if (legato > 0) {
        // Fade out the tongue/bow noise on slurred notes while the
        // preceding pitch is still ringing. Keep the sustain intact.
        auto connected = [&](float time) {
            float x = clamp01(time / (0.070f + std::min(0.10f, bank->lead)));
            return 1.f - legato * 0.78f * (1.f - x) * (1.f - x);
        };
        from *= connected(t);
        to *= connected(t + n / sr);
    }
    const bool filter = sieved || p->cut > 0 || mute > 0 || macro < 0.98f || arc > 0 || colourHz > 0;
    // The band may turn darker in the middle of a tone. The filter slips in under it, and what was once filtered stays so
    // until its end.
    const bool join = filter && !sieved && t > 0;
    sieved = filter;
    if (join) f1[0].join(left[0]), f1[1].join(right[0]);
    const auto sieve = [&](Svf& f, float x, int i) {
        const float y = f.low(x);
        return join ? lerp(x, y, (float)(i + 1) / (float)n) : y;
    };
    if (filter) {
        float c = 16000.f * macro;
        if (palmLoss > 0) {
            c = palmCut + (6600.f - palmCut) * std::exp(-t * 99.f);
            from *= std::exp(-palmLoss * t);
            to *= std::exp(-palmLoss * (t + (float)n / sr));
        } else if (mute > 0) {
            c = (420.f + 1500.f * vel) * (1.f + 1.6f * std::exp(-t * 60.f));
            from *= std::exp(-mute * 9.f * t);
            to *= std::exp(-mute * 9.f * (t + (float)n / sr));
        } else if (p->cut > 0) {
            c = p->cut * std::exp2(p->cutVel * (vel - 0.6f) * 2.f + p->track * (base - 60) / 12.f) * macro;
        }
        if (colourHz > 0 && pressure > 0) {
            float x = clamp01(1.f - (float)gate / (float)gate0);
            float air = kSin(vph + 1.71f * t) + 0.42f * kSin(3.2f * vph + 4.31f * t);
            float shape = 1.f + pressure * (0.09f * air + 0.34f * swell * (2.f*x-1.f));
            c = std::min(c, std::max(1700.f, colourHz * shape));
            float motion = 1.f + pressure * 0.039f * air;
            from *= motion;
            to *= motion;
        } else if (colourHz > 0) c = std::min(c, colourHz);
        // Wind and string overtones recede before the fundamental at
        // the end of a breath or stroke. A slur also softens the transient.
        if (arc > 0) {
            float end = clamp01(1.f - (float)gate / (0.23f * sr));
            c *= 1.f - 0.60f * arc * end * end;
            c *= 1.f - 0.43f * legato * clamp01(1.f - t / 0.08f);
        }
        for (int i = 0; i < bank->channels; ++i) f1[i].set(sr, c, mute > 0 ? 0.25f : 0.05f);
    }
    for (int i = 0; i < n; ++i) {
        float g = lerp(from, to, (float)i / n);
        left[i] = (filter ? sieve(f1[0], left[i], i) : left[i]) * g;
        if (stereo) right[i] = (filter ? sieve(f1[1], right[i], i) : right[i]) * g;
    }
    if (stage == 2 && tail.zone) {
        tail.read(*bank, left, right, n, midiToHz(base));
        if (damping) {
            tail.gain *= std::exp(-n / (0.008f * sr));
            if (tail.gain < 1e-10f) tail = {};
        }
    }
    for (int i = 0; i < n; ++i) {
        L[i] += left[i] * amp * panL;
        R[i] += (stereo ? right[i] : left[i]) * amp * panR;
    }
    if (!main.zone && !colour.zone && (stage != 2 || !tail.zone)) finish();
}

void Voice::analog(float* L, float* R, int n) {
    if (p->circuit != BassCircuit::None) { clubBass(L, R, n); return; }
    float e0 = n1 > 0 ? n1 : env, e1 = envelope(n);
    n1 = std::max(e1, 1e-9f);
    float bl[kStep]{}, br[kStep]{};
    int u = std::max(1, std::min(7, p->uni));
    float lvl = 0.5f / std::sqrt((float)u);
    for (int k = 0; k < u; k++) {
        float dt = hz * std::exp2(det[k] / 12.f) / sr, a = ph[k], pl = lvl * (1 - 0.7f * pan[k]), pr = lvl * (1 + 0.7f * pan[k]);
        float s[kStep];
        a = oscBlock(p->wave, a, dt, p->pw, s, n);
        for (int i = 0; i < n; i++) { bl[i] += s[i] * pl; br[i] += s[i] * pr; }
        ph[k] = a;
        if (p->wave2 >= 0) {
            float dt2 = dt * std::exp2(p->det2 / 12.f), a2 = ph2[k], m = p->mix2;
            a2 = oscBlock(p->wave2, a2, dt2, p->pw, s, n);
            for (int i = 0; i < n; i++) { bl[i] += s[i] * pl * m; br[i] += s[i] * pr * m; }
            ph2[k] = a2;
        }
    }
    brighten(bl, crisp[0], n);
    if (u > 1) brighten(br, crisp[1], n); else std::memcpy(br, bl, sizeof br);
    if (p->sub > 0) { float dt = hz / sr; for (int i = 0; i < n; i++) { float s = kSin(sph) * p->sub * 0.75f; sph += dt; if (sph >= 1) sph -= 1; bl[i] += s; br[i] += s; } }
    if (p->noise > 0) for (int i = 0; i < n; i++) { bl[i] += rng.range(-1, 1) * p->noise; br[i] += rng.range(-1, 1) * p->noise; }
    if (p->drive > 0) { const float g = 1 + 3.5f * p->drive; warmth.run(bl, br, n, g, 1.f / (0.55f + 0.45f * g)); }
    if (p->cut > 0) {
        float c = clampf(p->cut * std::exp2(p->cutVel * (vel - 0.6f) * 2.f + p->cutEnv * fenv + p->track * (base - 48) / 12.f) * macro, 40, 17000);
        bool stereo = u > 1;
        f1[0].set(sr, c, p->res); if (stereo) f1[1].set(sr, c, p->res);
        if (p->pole4) { f2[0].set(sr, c * 1.05f, p->res * 0.35f); if (stereo) f2[1].set(sr, c * 1.05f, p->res * 0.35f); }
        for (int i = 0; i < n; i++) {
            bl[i] = f1[0].low(bl[i]); if (p->pole4) bl[i] = f2[0].low(bl[i]);
            if (stereo) { br[i] = f1[1].low(br[i]); if (p->pole4) br[i] = f2[1].low(br[i]); } else br[i] = bl[i];
        }
    }
    float g = amp * e0 * 0.55f, gd = (amp * e1 * 0.55f - g) / (float)n;
    for (int i = 0; i < n; i++) { L[i] += bl[i] * g * panL; R[i] += br[i] * g * panR; g += gd; }
}

// A phase-locked sine carries the fundamental. Run the driven layer at
// twice the output rate, then remove its low end before mixing the sub
// back in. Neither the filter sweep nor the detuned pair can cancel it.
void Voice::clubBass(float* L, float* R, int n) {
    const bool neuro = p->circuit == BassCircuit::Neuro;
    const bool acid = p->circuit == BassCircuit::Acid;
    const bool reese = p->circuit == BassCircuit::Reese;
    const float rate = sr * 2;
    const float attack = fenv;
    const float e0 = n1 > 0 ? n1 : env, e1 = envelope(n);
    n1 = std::max(e1, 1e-9f);
    // Smooth abrupt macro changes while keeping the short accent envelope.
    n2 = t == 0 ? macro : lerp(n2, macro, 1.f - std::exp(-n / (0.008f * sr)));
    float accent = clamp01((vel - 0.68f) * 4.f);
    float sweep = p->cutEnv * attack * (acid ? 0.78f + 0.45f * accent : 1.f);
    float vowel = 0;
    if (neuro) {
        vowel = 0.68f * kSin(0.13f + t * 1.86f) + 0.32f * kSin(vph + t * 0.81f);
        sweep += 0.94f * vowel;
    }
    float octaves = sweep + p->cutVel * (vel - 0.6f) * 2 + p->track * (base - 36) / 12;
    float cutoff = clampf(p->cut * std::exp2(octaves) * n2, 80, 6500);
    float split = std::max(neuro ? 169.f : 89.f, 1.55f * hz);
    int channels = neuro ? 2 : 1;
    for (int c = 0; c < channels; ++c) {
        f1[c].set(rate, cutoff, p->res);
        if (neuro) {
            // The formant moves against the opening filter. A slight
            // difference on either side widens only the upper growl.
            float formant = (c ? 590.f : 525.f) * std::exp2(-0.74f * vowel);
            f2[c].set(rate, formant, 0.81f);
        } else f2[c].set(rate, cutoff * (acid ? 1.14f : 1.55f), 0.28f);
        fm3[0][c].set(rate, split, 0.29f);
        // The second high-pass works in mid/side, so the stereo
        // difference can be removed well above the crossover.
        fm3[1][c].set(rate, c ? 385.f : split, 0.29f);
        fm3[2][c].set(rate, std::min(sr * 0.34f, 9600.f), 0.29f);
    }
    // Only the rolling patch punches down in pitch at the start of a note.
    float dt = hz / rate;
    if (!neuro && !acid && !reese) dt *= 1.f + 0.54f * std::exp(-t * 145.f);
    const float drift = (1.11f + 0.44f * vowel) / rate;
    float width = 0.34f + 0.12f * attack;
    float mids = reese ? .95f : neuro ? 0.82f : acid ? 0.66f : 0.72f;
    float gain = amp * e0 * 0.26f, step = (amp * e1 * 0.26f - gain) / n;
    for (int i = 0; i < n; ++i) {
        float pair[2]{}, sub = 0;
        for (int j = 0; j < 2; ++j) {
            float fundamental = kSin(sph);
            sub += fundamental * p->sub;
            float band[2]{};
            if (neuro) {
                // Two drifting octave saws beat against a centre oscillator.
                float a = osc(0, ph[0], dt * 2 - drift, 0);
                float b = osc(0, ph2[0], dt * 2 + drift, 0);
                ph[0] = wrap(ph[0] + dt * 2 - drift);
                ph2[0] = wrap(ph2[0] + dt * 2 + drift);
                float core = 0.62f * osc(0, sph, dt, 0) + 0.40f * (a + b);
                float side = 0.23f * (a - b);
                for (int c = 0; c < 2; ++c) {
                    float raw = core + (c ? side : -side);
                    float low = f1[c].low(fastTanh(1.7f * raw));
                    float growl = low + 0.64f * f2[c].band(low);
                    band[c] = fastTanh(growl * p->drive);
                }
                float left = band[0];
                band[0] = 0.5f * (left + band[1]);
                band[1] = 0.5f * (left - band[1]);
            } else {
                float core;
                if (reese) {
                    // Beating saws with a gradually changing notch. Keep
                    // the sub phase coherent through the detuning and
                    // use the octave for definition on phone speakers.
                    const float gap = .81f / rate;
                    float a = osc(0, ph[0], dt-gap, 0);
                    float b = osc(0, ph2[0], dt+gap, 0);
                    ph[0] = wrap(ph[0] + dt-gap);
                    ph2[0] = wrap(ph2[0] + dt+gap);
                    float octave = osc(0, wrap(2*sph), 2*dt, 0);
                    core = fastTanh(1.13f*(a+b) + .64f*octave);
                } else if (acid) {
                    core = osc(0, sph, dt, 0) - 0.19f * osc(1, sph, dt, width);
                } else {
                    core = osc(0, wrap(sph * 2), dt * 2, 0) - 0.44f * fundamental;
                    core = fastTanh(core * 1.6f + 0.25f * kSin(sph * 3));
                }
                float low = f2[0].low(f1[0].low(core));
                band[0] = fastTanh(low * p->drive + 0.13f);
            }
            for (int c = 0; c < channels; ++c)
                pair[c] += fm3[2][c].low(fm3[1][c].high(fm3[0][c].high(band[c])));
            sph = wrap(sph + dt);
        }
        L[i] += (sub + mids * (pair[0] + pair[1])) * gain * 0.5f * panL;
        R[i] += (sub + mids * (pair[0] - pair[1])) * gain * 0.5f * panR;
        gain += step;
    }
}

void Voice::fm(float* L, float* R, int n) {
    float e0 = n1 > 0 ? n1 : env, e1 = envelope(n);
    n1 = std::max(e1, 1e-9f);
    float dt = hz / sr, v = 0.35f + 0.9f * vel, soft = 1.f / (1.f + std::max(0.f, base - 72.f) * 0.05f);
    // The depth sinks in a straight line. In steps it would ring at three kilohertz above a pure bass.
    const auto depth = [&](float most, float decay, float time, float open) { return most * v * soft * std::exp(-time / decay) * open / (2 * kPi) * 1.6f; };
    const float next = t + (float)n / sr, open = t == 0 ? macro : n2;
    n2 = lerp(open, macro, 1.f - std::exp(-(float)n / (0.008f * sr)));
    float i1 = depth(p->i1, p->d1, t, open), i2 = depth(p->i2, p->d2, t, open);
    const float s1 = (depth(p->i1, p->d1, next, n2) - i1) / (float)n, s2 = (depth(p->i2, p->d2, next, n2) - i2) / (float)n;
    float g = amp * e0 * 0.5f, gd = (amp * e1 * 0.5f - g) / (float)n;
    for (int i = 0; i < n; i++, i1 += s1, i2 += s2) {
        float m1 = kSin(ph[1]), m2 = kSin(ph[3]);
        float a = kSin(ph[0] + i1 * m1), b = kSin(ph[2] + i2 * m2);
        ph[0] += dt; ph[1] += dt * p->r1; ph[2] += dt * 1.0012f; ph[3] += dt * p->r2;
        for (int k = 0; k < 4; k++) if (ph[k] >= 1) ph[k] -= std::floor(ph[k]);
        L[i] += (a + 0.55f * b) * g * panL; R[i] += (0.6f * a + 0.95f * b) * g * panR; g += gd;
    }
}

void Voice::pluck(float* L, float* R, int n) {
    float e0 = n1 > 0 ? n1 : env, e1 = envelope(n);
    n1 = std::max(e1, 1e-9f);
    float period = sr / hz - 0.5f, fb = std::pow(10.f, -3.f / (std::max(0.1f, p->d * 2.2f) * hz)), damp = clampf(0.35f + 0.5f * vel, 0, 0.95f);
    f1[0].set(sr, clampf(p->cut * std::exp2(p->cutVel * (vel - 0.6f) * 2) * macro, 200, 15000), p->res);
    float g = amp * e0 * 0.9f, gd = (amp * e1 * 0.9f - g) / (float)n;
    for (int i = 0; i < n; i++) {
        int d = (int)period; float f = period - (float)d;
        float a = ks[(size_t)((ksW - d) & 4095)], b = ks[(size_t)((ksW - d - 1) & 4095)];
        float x = lerp(a, b, f);
        ksLp += damp * (x - ksLp);
        ks[(size_t)ksW] = ksLp * fb;
        ksW = (ksW + 1) & 4095;
        float y = x - ksDcx + 0.997f * ksDc; ksDcx = x; ksDc = y;
        y = f1[0].low(y) * g; g += gd;
        L[i] += y * panL; R[i] += y * panR;
    }
}

void Voice::organ(float* L, float* R, int n) {
    float e0 = n1 > 0 ? n1 : env, e1 = envelope(n);
    n1 = std::max(e1, 1e-9f);
    int o = base > 88 ? 2 : (base > 76 ? 1 : 0);
    const float *w = kOrgan.t[0][o], *w3 = kOrgan.t[1][o], *w5 = kOrgan.t[2][o];
    const float next = t + (float)n / sr;
    float dt = hz * 0.5f / sr, perc = 0.5f * vel * std::exp(-t / 0.13f), click = 0.16f * std::exp(-t / 0.004f);
    const float percStep = (0.5f * vel * std::exp(-next / 0.13f) - perc) / (float)n, clickStep = (0.16f * std::exp(-next / 0.004f) - click) / (float)n;
    const bool flt = sieved || p->cut > 0 || macro < 0.98f;
    if (flt) f1[0].set(sr, (p->cut > 0 ? p->cut : 14000) * macro, 0.05f);
    const bool join = flt && !sieved && t > 0;
    sieved = flt;
    float g = amp * e0 * 0.5f, gd = (amp * e1 * 0.5f - g) / (float)n;
    for (int i = 0; i < n; i++) {
        float x = ph[0] * 2048.f; int k = (int)x;
        float y = ph[2] * 2048.f, q = ph[3] * 2048.f; int ky = (int)y, kq = (int)q;
        float s = lerp(w[k], w[k + 1], x - (float)k) + lerp(w3[ky], w3[ky + 1], y - (float)ky) + lerp(w5[kq], w5[kq + 1], q - (float)kq) + perc * kSin(ph[1]) + click * rng.range(-1, 1);
        ph[0] += dt; if (ph[0] >= 1) ph[0] -= 1;
        ph[2] += dt * 3 * 0.99887f; if (ph[2] >= 1) ph[2] -= std::floor(ph[2]);
        ph[3] += dt * 5 * 1.0079f; if (ph[3] >= 1) ph[3] -= std::floor(ph[3]);
        ph[1] += dt * 6; if (ph[1] >= 1) ph[1] -= std::floor(ph[1]);
        if (join && i == 0) f1[0].join(s);
        if (flt) { const float y = f1[0].low(s); s = join ? lerp(s, y, (float)(i + 1) / (float)n) : y; }
        L[i] += s * g * panL; R[i] += s * g * panR; g += gd;
        perc += percStep, click += clickStep;
    }
}

// One clipped syllable. A softer release closes sooner, and a repeated
// cut keeps the same onset instead of starting another detuned choir.
void Voice::vocalCut(float* L, float* R, int n) {
    const float e0 = env, e1 = envelope(n);
    const float onset = std::exp(-t * 64.f);
    const float close = clamp01((t - .042f) * 7.4f);
    const float back = clamp01((vel - .55f) * 4.5f);
    const float vowel = close*close*(3 - 2*close);
    float pitch = 1.f + .012f * (base - 62);
    float f0 = lerp(650.f, 410.f, vowel) - onset * 210.f;
    float f1Hz = lerp(1990.f, 1010.f, back) + vowel*lerp(460.f,-220.f,back);
    fm3[0][0].set(sr, pitch*f0, .81f);
    fm3[1][0].set(sr, pitch*f1Hz, .89f);
    fm3[2][0].set(sr, pitch*(2990.f-370.f*back), .9f);
    float dp = hz*(1.f-.028f*onset+.002f*kSin(vph+9.3f*t))/sr;
    float a = ph[0], g = amp*e0*.48f, dg = (amp*e1*.48f-g)/n;
    for (int i=0; i<n; ++i) {
        float open = a < .68f ? a*(1.f/.68f) : 1.f;
        float flow = open*(1.f-open);
        // Asymmetric glottal pulse, its steep return and a short aspirate.
        float pulse = 3.4f*flow*(1.f-3.f*open);
        float air = rng.range(-1,1)*(.022f+.29f*onset)*(.43f+flow*2.f);
        float src = pulse*(1.f-.58f*onset)+air;
        float y = .2f*src+.43f*fm3[0][0].band(src)+.52f*fm3[1][0].band(src)
                 +.28f*fm3[2][0].band(src)+.55f*air;
        L[i]+=y*g*panL; R[i]+=y*g*panR;
        g+=dg;
        a=wrap(a+dp);
    }
    ph[0]=a;
}

void Voice::choir(float* L, float* R, int n) {
    float e0 = n1 > 0 ? n1 : env, e1 = envelope(n);
    n1 = std::max(e1, 1e-9f);
    bool solo = p->mono;
    int u = solo ? 2 : 4;
    float bl[kStep]{}, br[kStep]{};
    for (int k = 0; k < u; k++) {
        float wob = 0.10f * std::sin(2 * kPi * (vph + (float)k * 0.23f + t * (4.6f + 0.35f * (float)k))) * std::min(1.f, t * 1.5f);
        float dt = hz * std::exp2(((solo ? 0.05f : 0.15f) * ((float)k - (float)(u - 1) * 0.5f) + wob * (solo ? 0.4f : 1.f)) / 12.f) / sr, a = ph[k];
        float s[kStep], sl = k & 1 ? 1.f : 0.35f, sr2 = k & 1 ? 0.35f : 1.f;
        a = oscBlock(0, a, dt, 0.5f, s, n);
        for (int i = 0; i < n; i++) { bl[i] += s[i] * sl; br[i] += s[i] * sr2; }
        ph[k] = a;
    }
    float breath = solo ? 0.03f : 0.05f;
    // Vowels drift between "ooh" and "aah"; louder notes open the mouth.
    float o = clamp01((p->drive > 0.5f ? 0.5f + 0.5f * std::sin(t * 9.f) : 0.25f + 0.22f * std::sin(t * 0.7f + vph * 6)) + 0.5f * (vel - 0.5f)) * std::min(1.f, macro * 1.2f);
    static const float U[3] = {340, 780, 2500}, A[3] = {740, 1180, 2750}, G[3] = {1.0f, 0.55f, 0.20f};
    float shift = 1 + 0.004f * (base - 60);
    for (int k = 0; k < 3; k++) for (int c = 0; c < 2; c++) fm3[k][c].set(sr, lerp(U[k], A[k], o) * shift, k == 0 ? 0.86f : 0.90f);
    float g = amp * e0 * 0.34f, gd = (amp * e1 * 0.34f - g) / (float)n;
    for (int i = 0; i < n; i++) {
        float a = bl[i] + breath * rng.range(-1, 1), b = br[i] + breath * rng.range(-1, 1), x = 0.05f * a, y = 0.05f * b;
        for (int k = 0; k < 3; k++) { x += G[k] * 0.42f * fm3[k][0].band(a); y += G[k] * 0.42f * fm3[k][1].band(b); }
        L[i] += x * g * panL; R[i] += y * g * panR; g += gd;
    }
}

void Voice::effect(float* L, float* R, int n) {
    float e0 = n1 > 0 ? n1 : env, e1 = envelope(n);
    n1 = std::max(e1, 1e-9f);
    float x = clamp01(1.f - (float)gate / (float)gate0), g = amp * e0, gd = (amp * e1 - g) / (float)n;
    if (p->kind == Kind::Riser) {
        float c = 280.f * std::exp2(5.f * x), dt = midiToHz(base - 12 + 24 * x * x) / sr;
        for (int q = 0; q < 2; q++) f1[q].set(sr, c, 0.55f);
        float v = 0.05f + 0.55f * x * x;
        for (int i = 0; i < n; i++) {
            float s = 0.10f * osc(0, ph[0], dt, 0.5f); ph[0] += dt; if (ph[0] >= 1) ph[0] -= 1;
            L[i] += (f1[0].band(rng.range(-1, 1)) + s) * v * g; R[i] += (f1[1].band(rng.range(-1, 1)) + s) * v * g; g += gd;
        }
    } else if (p->kind == Kind::Impact) {
        for (int q = 0; q < 2; q++) f1[q].set(sr, 180.f + 5200.f * std::exp(-t / 0.18f), 0.1f);
        for (int i = 0; i < n; i++) {
            float tt = t + (float)i / sr, dt = (34.f + 70.f * std::exp(-tt / 0.06f)) / sr;
            ph[0] += dt; if (ph[0] >= 1) ph[0] -= 1;
            float boom = 0.8f * kSin(ph[0]) * std::exp(-tt / 0.75f), a = 0.45f * std::exp(-tt / 0.6f);
            L[i] += (boom + a * f1[0].low(rng.range(-1, 1))) * g; R[i] += (boom + a * f1[1].low(rng.range(-1, 1))) * g; g += gd;
        }
    } else if (p->kind == Kind::Vinyl) {
        f1[0].set(sr, 5200, 0.1f); f1[1].set(sr, 5200, 0.1f); f2[0].set(sr, 2300, 0.4f); f2[1].set(sr, 2600, 0.4f);
        for (int i = 0; i < n; i++) {
            float hiss = 0.010f, pl = 0, pr = 0;
            if (rng.f() < 0.00022f) (rng.f() < 0.5f ? pl : pr) = rng.range(0.3f, 1.f) * (rng.f() < 0.12f ? 2.2f : 0.8f);
            float a = f1[0].low(rng.range(-1, 1)) * hiss + f2[0].band(pl) * 0.8f, b = f1[1].low(rng.range(-1, 1)) * hiss + f2[1].band(pr) * 0.8f;
            L[i] += a * g; R[i] += b * g; g += gd;
        }
    } else {
        float w = 500.f + 420.f * std::sin(t * 0.21f + vph * 6.f) + 180.f * std::sin(t * 0.57f);
        f1[0].set(sr, w * 1.1f, 0.62f); f1[1].set(sr, w * 0.9f + 90, 0.62f);
        for (int i = 0; i < n; i++) { L[i] += f1[0].band(rng.range(-1, 1)) * 0.16f * g; R[i] += f1[1].band(rng.range(-1, 1)) * 0.16f * g; g += gd; }
    }
}

}  // namespace mg
