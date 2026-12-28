#include "voice.h"

namespace mg {

namespace {
constexpr int kStep = 16;  // frames between updates of envelopes, filters and pitch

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
// A block of a band-limited wave without branches, so that the compiler can do several samples at once.
inline float blepB(float t, float dt, float inv) {
    float a = t * inv, b = (t - 1.f) * inv;
    return (t < dt ? a + a - a * a - 1.f : 0.f) + (t > 1.f - dt ? b * b + b + b + 1.f : 0.f);
}
inline float wrap(float x) { return x - (float)(int)x; }
float oscBlock(int wave, float ph, float dt, float pw, float* out, int n) {
    float inv = 1.f / dt;
    if (wave == 0) for (int i = 0; i < n; i++) { float t = wrap(ph + dt * (float)i); out[i] = 2.f * t - 1.f - blepB(t, dt, inv); }
    else if (wave == 1) for (int i = 0; i < n; i++) { float t = wrap(ph + dt * (float)i), q = wrap(t + 1.f - pw); out[i] = (t < pw ? 1.f : -1.f) + blepB(t, dt, inv) - blepB(q, dt, inv); }
    else for (int i = 0; i < n; i++) out[i] = osc(wave, wrap(ph + dt * (float)i), dt, pw);
    return wrap(ph + dt * (float)n);
}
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
    legato = n.legato;
    arc = n.arc;
    damping = false;
    rng = Rng(seed);
    sr = rate;
    channel = n.channel;
    outgoing = n.outgoing;
    key = (int)std::lround(n.key);
    base = n.key + n.bend;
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
    env = p->a <= 0.0015f ? 1.f : 0.f;
    envStep = p->a <= 0.0015f ? 0.f : (float)kStep / (p->a * sr);
    relK = std::exp(-(float)kStep / (std::max(0.004f, p->r) * 0.32f * sr));
    fenv = 1;
    vph = rng.f();
    float a = (clampf(n.pan, -1, 1) + 1) * kPi * 0.25f;
    panL = std::cos(a) * 1.4142f;
    panR = std::sin(a) * 1.4142f;
    for (auto& f : f1) f = Svf();
    for (auto& f : f2) f = Svf();
    for (auto& q : fm3) for (auto& f : q) f = Svf();
    n1 = n2 = 0;
    level = amp;
    if (p->kind == Kind::Sample) {
        if (bank) startSample(turn);
        if (!main.zone) { finish(); return; }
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

float Voice::envelope() {
    if (stage == 0) { env += envStep * (envStep > 0 ? 1.f : 0.f); if (env >= 1.f || envStep == 0) { env = 1.f; stage = 1; } }
    else if (stage == 1) { if (p->s < 1.f) env += (p->s - env) * (1.f - std::exp(-(float)kStep / (p->d * 0.4f * sr))); }
    else env *= relK;
    fenv += (p->fs - fenv) * (1.f - std::exp(-(float)kStep / (p->fd * sr)));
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
        hz = midiToHz(base + s + v);
        float* l = L + at;
        float* r = R + at;
        switch (p->kind) {
            case Kind::Sample: sample(l, r, m); break;
            case Kind::Analog: analog(l, r, m); break;
            case Kind::Fm: fm(l, r, m); break;
            case Kind::Pluck: pluck(l, r, m); break;
            case Kind::Organ: organ(l, r, m); break;
            case Kind::Choir: choir(l, r, m); break;
            default: effect(l, r, m); break;
        }
        peak = std::max(peak, before);
        t += (float)m / sr;
        at += m;
        if (stage != 2) { gate -= m; if (gate <= 0) release(); }
        if ((stage == 2 || (stage >= 1 && p->s <= 0.f)) && env < 0.0006f && !tail.zone) finish();
    }
    level = peak * amp;
}

void Voice::Take::open(const Zone& z, float scale, float amount) {
    zone = &z;
    pos = z.start;
    end = pos + (z.loopLen ? z.loop + z.loopLen : z.len - 3);
    gain = amount * z.gain / 32768.f;
    rate = scale / midiToHz(z.root);
}

void Voice::startSample(uint32_t turn) {
    int velocity = (int)std::lround(vel * 127.f);
    auto z = bank->find(key, velocity, turn);
    if (!z) return;
    const float scale = (float)bank->sr / sr;
    const std::string_view family = p->fam;
    const bool wind = family == "sax" || family == "wind" || family == "brass";
    const bool sustained = wind || family == "strings";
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
    if (family == "drums" || family == "perc") {
        // Stick contact is short even when a cymbal rings out for seconds.
        // Closing the hi-hat can still choke it early (Engine::start).
        if (liveKit) {
            // Softer strokes lose stick noise while the body of the drum
            // is still audible. Leave the hard rim and crash transients
            // alone. Do not mix two attacks from different recordings.
            if (key == 38 || key == 40 || key == 42 || key == 44 || key == 51) {
                const float open = clamp01((vel - 0.30f) / (key == 38 || key == 40 ? 0.38f : 0.53f));
                colourHz = lerp(key == 38 || key == 40 ? 3900.f : 6400.f, 16700.f, open);
                if (open >= 1.f) colourHz = 0;
            }
            float ring = 0;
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
    const float width = 6.f;
    if (next < 0 || next > 127 || std::fabs(v - edge) >= width) return;
    const auto adj = bank->find(takeKey, next, turn);
    if (!adj || adj->start == z->start || std::fabs(adj->root - z->root) > 2.2f) return;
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
}

void Voice::Take::read(const Bank& data, float* left, float* right, int frames, float frequency) {
    if (!zone) return;
    const int16_t* d = data.pcm.data();
    const int channels = data.channels;
    double step = (double)frequency * rate;
    for (int i = 0; i < frames; ++i) {
        if (pos >= end) {
            if (!zone->loopLen) { zone = nullptr; break; }
            do pos -= zone->loopLen; while (pos >= end);
        }
        size_t k = (size_t)pos;
        float f = (float)(pos - k);
        auto interpolate = [&](int ch) {
            const int16_t* y = d + k * channels + ch;
            float y0 = k > zone->start ? y[-channels] : y[0];
            float y1 = y[0], y2 = y[channels], y3 = y[2 * channels];
            float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
            float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            return (((c3 * f + c2) * f + c1) * f + y1) * gain;
        };
        float a = interpolate(0);
        left[i] += a;
        right[i] += channels == 1 ? a : interpolate(1);
        pos += step;
    }
}

void Voice::sample(float* L, float* R, int n) {
    float left[kStep]{}, right[kStep]{};
    main.read(*bank, left, right, n, hz);
    colour.read(*bank, left, right, n, hz);
    resonance.read(*bank, left, right, n, hz);
    float from = n1 > 0 ? n1 : env;
    float to = envelope();
    n1 = std::max(to, 1e-9f);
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
    bool filter = p->cut > 0 || mute > 0 || macro < 0.98f || arc > 0 || colourHz > 0;
    if (filter) {
        float c = 16000.f * macro;
        if (mute > 0) {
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
        for (auto& f : f1) f.set(sr, c, mute > 0 ? 0.25f : 0.05f);
    }
    for (int i = 0; i < n; ++i) {
        float g = lerp(from, to, (float)i / n);
        left[i] = (filter ? f1[0].low(left[i]) : left[i]) * g;
        right[i] = (filter ? f1[1].low(right[i]) : right[i]) * g;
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
        R[i] += right[i] * amp * panR;
    }
    if (!main.zone && !colour.zone && (stage != 2 || !tail.zone)) finish();
}

void Voice::analog(float* L, float* R, int n) {
    if (p->circuit != BassCircuit::None) { clubBass(L, R, n); return; }
    float e0 = n1 > 0 ? n1 : env, e1 = envelope();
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
    if (p->sub > 0) { float dt = hz / sr; for (int i = 0; i < n; i++) { float s = kSin(sph) * p->sub * 0.75f; sph += dt; if (sph >= 1) sph -= 1; bl[i] += s; br[i] += s; } }
    if (p->noise > 0) for (int i = 0; i < n; i++) { bl[i] += rng.range(-1, 1) * p->noise; br[i] += rng.range(-1, 1) * p->noise; }
    if (p->drive > 0) { float g = 1 + 3.5f * p->drive, o = 1.f / (0.55f + 0.45f * g); for (int i = 0; i < n; i++) { bl[i] = fastTanh(bl[i] * g) * o; br[i] = fastTanh(br[i] * g) * o; } }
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
    const float rate = sr * 2;
    const float attack = fenv;
    const float e0 = n1 > 0 ? n1 : env, e1 = envelope();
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
    if (!neuro && !acid) dt *= 1.f + 0.54f * std::exp(-t * 145.f);
    const float drift = (1.11f + 0.44f * vowel) / rate;
    float width = 0.34f + 0.12f * attack;
    float mids = neuro ? 0.82f : acid ? 0.66f : 0.72f;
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
                if (acid) {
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
    float e0 = n1 > 0 ? n1 : env, e1 = envelope();
    n1 = std::max(e1, 1e-9f);
    float dt = hz / sr, v = 0.35f + 0.9f * vel, soft = 1.f / (1.f + std::max(0.f, base - 72.f) * 0.05f);
    float i1 = p->i1 * v * soft * std::exp(-t / p->d1) * macro / (2 * kPi) * 1.6f, i2 = p->i2 * v * soft * std::exp(-t / p->d2) * macro / (2 * kPi) * 1.6f;
    float g = amp * e0 * 0.5f, gd = (amp * e1 * 0.5f - g) / (float)n;
    for (int i = 0; i < n; i++) {
        float m1 = kSin(ph[1]), m2 = kSin(ph[3]);
        float a = kSin(ph[0] + i1 * m1), b = kSin(ph[2] + i2 * m2);
        ph[0] += dt; ph[1] += dt * p->r1; ph[2] += dt * 1.0012f; ph[3] += dt * p->r2;
        for (int k = 0; k < 4; k++) if (ph[k] >= 1) ph[k] -= std::floor(ph[k]);
        L[i] += (a + 0.55f * b) * g * panL; R[i] += (0.6f * a + 0.95f * b) * g * panR; g += gd;
    }
}

void Voice::pluck(float* L, float* R, int n) {
    float e0 = n1 > 0 ? n1 : env, e1 = envelope();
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
    float e0 = n1 > 0 ? n1 : env, e1 = envelope();
    n1 = std::max(e1, 1e-9f);
    int o = base > 88 ? 2 : (base > 76 ? 1 : 0);
    const float *w = kOrgan.t[0][o], *w3 = kOrgan.t[1][o], *w5 = kOrgan.t[2][o];
    float dt = hz * 0.5f / sr, perc = 0.5f * vel * std::exp(-t / 0.13f), click = 0.16f * std::exp(-t / 0.004f);
    if (p->cut > 0) f1[0].set(sr, p->cut * macro, 0.05f);
    else if (macro < 0.98f) f1[0].set(sr, 14000 * macro, 0.05f);
    bool flt = p->cut > 0 || macro < 0.98f;
    float g = amp * e0 * 0.5f, gd = (amp * e1 * 0.5f - g) / (float)n;
    for (int i = 0; i < n; i++) {
        float x = ph[0] * 2048.f; int k = (int)x;
        float y = ph[2] * 2048.f, q = ph[3] * 2048.f; int ky = (int)y, kq = (int)q;
        float s = lerp(w[k], w[k + 1], x - (float)k) + lerp(w3[ky], w3[ky + 1], y - (float)ky) + lerp(w5[kq], w5[kq + 1], q - (float)kq) + perc * kSin(ph[1]) + click * rng.range(-1, 1);
        ph[0] += dt; if (ph[0] >= 1) ph[0] -= 1;
        ph[2] += dt * 3 * 0.99887f; if (ph[2] >= 1) ph[2] -= std::floor(ph[2]);
        ph[3] += dt * 5 * 1.0079f; if (ph[3] >= 1) ph[3] -= std::floor(ph[3]);
        ph[1] += dt * 6; if (ph[1] >= 1) ph[1] -= std::floor(ph[1]);
        if (flt) s = f1[0].low(s);
        L[i] += s * g * panL; R[i] += s * g * panR; g += gd;
    }
}

void Voice::choir(float* L, float* R, int n) {
    float e0 = n1 > 0 ? n1 : env, e1 = envelope();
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
    float e0 = n1 > 0 ? n1 : env, e1 = envelope();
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
