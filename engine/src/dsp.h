// Building blocks of the mix: filters, dynamics, saturation, chorus, delay and reverb. All work on kBlock frames.
#pragma once
#include "common.h"

namespace mg {

// Untouched up to full scale, then it bends and never passes one and a half.
inline float guard(float x) {
    const float a = std::fabs(x);
    if (a <= 1.f) return x;
    const float y = 1.5f - .25f / (a - .5f);
    return x < 0 ? -y : y;
}
inline float fastTanh(float x) {
    x = clampf(x, -4.5f, 4.5f);
    float x2 = x * x;
    return clampf(x * (135135.f + x2 * (17325.f + x2 * (378.f + x2))) / (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f))), -1.f, 1.f);
}

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] = {0, 0}, z2[2] = {0, 0};
    float px[2] = {0, 0}, py[2] = {0, 0};                 // the last sample that went in and the one that came out
    bool on = false;
    void off() { on = false; }
    void set(float B0, float B1, float B2, float A0, float A1, float A2) { float i = 1.f / A0; b0 = B0 * i; b1 = B1 * i; b2 = B2 * i; a1 = A1 * i; a2 = A2 * i; on = true; }
    void highpass(float sr, float f, float q = 0.707f) { float w = 2 * kPi * clampf(f, 10, sr * 0.45f) / sr, c = std::cos(w), a = std::sin(w) / (2 * q); set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    void lowpass(float sr, float f, float q = 0.707f) { float w = 2 * kPi * clampf(f, 10, sr * 0.45f) / sr, c = std::cos(w), a = std::sin(w) / (2 * q); set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
    void peak(float sr, float f, float db, float q) { float A = std::pow(10.f, db / 40), w = 2 * kPi * f / sr, c = std::cos(w), a = std::sin(w) / (2 * q); set(1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
    void shelf(float sr, float f, float db, bool high) {
        float A = std::pow(10.f, db / 40), w = 2 * kPi * f / sr, c = std::cos(w), a = std::sin(w) / 2 * std::sqrt(2.f), s = 2 * std::sqrt(A) * a;
        if (high) set(A * ((A + 1) + (A - 1) * c + s), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - s), (A + 1) - (A - 1) * c + s, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - s);
        else set(A * ((A + 1) - (A - 1) * c + s), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - s), (A + 1) + (A - 1) * c + s, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - s);
    }
    void run(float* x, int n, int ch) {
        if (!on) return;
        float s1 = z1[ch], s2 = z2[ch];
        for (int i = 0; i < n; i++) { float in = x[i], y = b0 * in + s1; s1 = b1 * in - a1 * y + s2; s2 = b2 * in - a2 * y; x[i] = y; }
        z1[ch] = std::fabs(s1) < 1e-15f ? 0 : s1;
        z2[ch] = std::fabs(s2) < 1e-15f ? 0 : s2;
    }
    void rest() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    bool atRest() const {
        return !on || (z1[0] == 0 && z1[1] == 0 && z2[0] == 0 && z2[1] == 0);
    }
    // New settings under a tone that still rings. The wave goes on from where the old filter left it and glides over by
    // itself. Started from zero it would click.
    void takeOver(const Biquad& was) {
        const bool same = on == was.on && b0 == was.b0 && b1 == was.b1 && b2 == was.b2 && a1 == was.a1 && a2 == was.a2;
        for (int c = 0; c < 2; ++c) {
            px[c] = was.px[c], py[c] = was.py[c];
            z1[c] = same ? was.z1[c] : py[c] - b0 * px[c];
            z2[c] = same ? was.z2[c] : (1 + a1) * py[c] - (b0 + b1) * px[c];
        }
    }
    // Keep one stereo kernel for all callers so inlining into a
    // saturated amplifier cannot change floating-point contraction.
    [[gnu::noinline]] void run(float* l, float* r, int n) {
        px[0] = l[n - 1], px[1] = r[n - 1];
        if (!on) { py[0] = px[0], py[1] = px[1]; return; }
        // Each channel depends on its last sample. Process the two
        // independent recurrences together, preserving their operation order.
        float l1 = z1[0], l2 = z2[0], r1 = z1[1], r2 = z2[1];
        for (int i = 0; i < n; ++i) {
            float left = l[i], right = r[i];
            float yl = b0 * left + l1, yr = b0 * right + r1;
            l1 = b1 * left - a1 * yl + l2;
            r1 = b1 * right - a1 * yr + r2;
            l2 = b2 * left - a2 * yl;
            r2 = b2 * right - a2 * yr;
            l[i] = yl;
            r[i] = yr;
        }
        py[0] = l[n - 1], py[1] = r[n - 1];
        z1[0] = std::fabs(l1) < 1e-15f ? 0 : l1;
        z1[1] = std::fabs(r1) < 1e-15f ? 0 : r1;
        z2[0] = std::fabs(l2) < 1e-15f ? 0 : l2;
        z2[1] = std::fabs(r2) < 1e-15f ? 0 : r2;
    }
};

// Zero-delay state-variable filter: stable under fast modulation, used inside voices.
struct Svf {
    float ic1 = 0, ic2 = 0, g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;
    void join(float x) { ic1 = 0; ic2 = x; }              // comes in where the wave is just now, a low pass that starts from zero would click
    void set(float sr, float f, float res) { g = std::tan(kPi * clampf(f, 16.f, sr * 0.46f) / sr); k = 2.f - 1.96f * clamp01(res); a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    float low(float v0) { float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; return v2; }
    float high(float v0) { float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; return v0 - k * v1 - v2; }
    float band(float v0) { float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; return v1; }
};

// A drum carries a different weight in every kind of music. Split a stroke into six bands and move each one in
// time: how hard the beater hits, how long the skin rings, how soon the wires fall silent.
struct Mould {
    static constexpr int Edges = 5;
    const Contour* shape = nullptr;
    bool steady = false;           // an open cymbal keeps ringing: only its colour changes
    float a1[Edges]{}, a2[Edges]{}, a3[Edges]{}, z[2][Edges][6]{}, g[Edges + 1]{};
    void start(const Contour* contour, bool still, float sr) {
        shape = contour;
        steady = still;
        if (!shape) return;
        static constexpr float edge[Edges] = {110, 250, 700, 2000, 5000};
        for (int e = 0; e < Edges; ++e) {
            const float w = std::tan(kPi * edge[e] / sr);
            a1[e] = 1.f / (1.f + w * (w + 1.4142136f)); a2[e] = w * a1[e]; a3[e] = w * a2[e];
        }
        std::memset(z, 0, sizeof z);
        for (int b = 0; b <= Edges; ++b) g[b] = at(b, 0);
    }
    float at(int band, float t) const {
        static constexpr float when[5] = {.005f, .025f, .060f, .110f, .190f};
        const Contour& c = *shape;
        if (steady) return dbToGain(c[1][band]);
        if (t <= when[0]) return dbToGain(c[0][band]);
        for (int i = 1; i < 5; ++i)
            if (t < when[i]) return dbToGain(lerp(c[i - 1][band], c[i][band], (t - when[i - 1]) / (when[i] - when[i - 1])));
        return dbToGain(c[4][band]);
    }
    void run(float* left, float* right, int n, float until) {
        float step[Edges + 1];
        for (int b = 0; b <= Edges; ++b) step[b] = (at(b, until) - g[b]) / (float)n;
        for (int side = 0; side < (right ? 2 : 1); ++side) {
            float* y = side ? right : left;
            float gain[Edges + 1];
            std::memcpy(gain, g, sizeof gain);
            for (int i = 0; i < n; ++i) {
                float x = y[i], sum = 0;
                for (int e = 0; e < Edges; ++e) {
                    float* s = z[side][e];
                    auto split = [&](float in, float* m, float& high) {
                        const float v3 = in - m[1], v1 = a1[e] * m[0] + a2[e] * v3, v2 = m[1] + a2[e] * m[0] + a3[e] * v3;
                        m[0] = 2 * v1 - m[0]; m[1] = 2 * v2 - m[1];
                        high = in - 1.4142136f * v1 - v2;
                        return v2;
                    };
                    float high, rest;
                    const float low = split(x, s, high);
                    sum += gain[e] * split(low, s + 2, rest);
                    split(high, s + 4, x);
                }
                y[i] = sum + gain[Edges] * x;
                for (int b = 0; b <= Edges; ++b) gain[b] += step[b];
            }
        }
        for (int b = 0; b <= Edges; ++b) g[b] += step[b] * (float)n;
    }
};

struct Smooth {  // a gain that glides
    float v = 0, target = 0, step = 0;
    int left = 0;
    void jump(float x) { v = target = x; left = 0; }
    void to(float x, float frames) { target = x; left = std::max(1, (int)(frames / kBlock)); step = (x - v) / (float)left; }
    float tick() { if (left > 0) { v += step; if (--left == 0) v = target; } return v; }
};

struct Compressor {
    float env = 0, att = 0, rel = 0, thr = 1, ratio = 1, makeup = 1;
    float reduction = 1;
    float sieve = 0, low[2]{};                               // above 0 it does not listen to the deep tones
    void set(float sr, float thrDb, float r, float attMs, float relMs, float makeDb) { thr = dbToGain(thrDb); ratio = r; att = 1 - std::exp(-1.f / (sr * attMs * 0.001f)); rel = 1 - std::exp(-1.f / (sr * relMs * 0.001f)); makeup = dbToGain(makeDb); }
    void run(float* l, float* r, int n) {
        float g0 = reduction;
        float e = env;
        if (sieve > 0) for (int i = 0; i < n; i++) {
            low[0] += sieve * (l[i] - low[0]);
            low[1] += sieve * (r[i] - low[1]);
            float x = std::max(std::fabs(l[i] - low[0]), std::fabs(r[i] - low[1]));
            e += (x > e ? att : rel) * (x - e);
        }
        else for (int i = 0; i < n; i++) { float x = std::max(std::fabs(l[i]), std::fabs(r[i])); e += (x > e ? att : rel) * (x - e); }
        env = e;
        float g1 = e > thr ? std::pow(e / thr, 1.f / ratio - 1.f) : 1.f;
        float d = (g1 - g0) / (float)n, g = g0;
        for (int i = 0; i < n; i++) { g += d; l[i] *= g * makeup; r[i] *= g * makeup; }
        reduction = g1;
    }
};

// A warm circuit. What it adds to the sound is worked out at twice the rate, so that the overtones do not fold back down as
// something that belongs to no note. The sound itself passes as it is.
struct Warmth {
    static constexpr int Half = 8;
    float in[2][Half]{}, bent[2][2 * Half]{};
    static const float* taps() {
        static const auto t = [] {
            std::array<float, Half> c{};
            float sum = 0;
            for (int k = 0; k < Half; ++k) { const float x = (float)k - 3.5f, w = std::cos(kPi * x / (Half + 1.f)); sum += c[(size_t)k] = std::sin(kPi * x) / (kPi * x) * w; }
            for (float& v : c) v /= sum;
            return c;
        }();
        return t.data();
    }
    void run(float* l, float* r, int n, float push, float back) {
        const float* c = taps();
        const auto added = [&](float v) { return back * (fastTanh(push * v) - push * v); };
        for (int side = 0; side < 2; ++side) {
            float* x = side ? r : l;
            float y[Half + kBlock], on[Half + kBlock], off[Half + kBlock];   // the samples, and what lies half way between them
            std::memcpy(y, in[side], sizeof in[side]);
            std::memcpy(y + Half, x, sizeof(float) * (size_t)n);
            std::memcpy(on, bent[side], sizeof(float) * Half);
            std::memcpy(off, bent[side] + Half, sizeof(float) * Half);
            for (int i = 0; i < n; ++i) {
                float s[4]{};
                for (int g = 0; g < Half; g += 4) for (int j = 0; j < 4; ++j) s[j] += c[g + j] * y[i + 1 + g + j];
                off[Half + i] = added((s[0] + s[1]) + (s[2] + s[3]));
                on[Half + i] = added(y[i + 5]);
            }
            for (int i = 0; i < n; ++i) {
                float s[4]{};
                for (int g = 0; g < Half; g += 4) for (int j = 0; j < 4; ++j) s[j] += c[g + j] * off[i + 1 + g + j];
                x[i] = back * push * y[i + 1] + .5f * (on[i + 4] + (s[0] + s[1]) + (s[2] + s[3]));
            }
            std::memcpy(in[side], y + n, sizeof in[side]);
            std::memcpy(bent[side], on + n, sizeof(float) * Half);
            std::memcpy(bent[side] + Half, off + n, sizeof(float) * Half);
        }
    }
};

// So close to a microphone every s is as loud as the vowel beside it, and at full volume it cuts. Above five kilohertz a
// voice may come only this near to its own usual loudness. What is more is turned down while it lasts.
struct Silk {
    static constexpr int Step = 16;
    Svf split[2];
    float sr = 48000, body = 0, hiss = 0, cut = 1, heard = 0;
    void init(float s) { *this = {}; sr = s; for (auto& f : split) f.set(s, 5000, .3f); }
    void run(float* l, float* r, int n, float nearDb) {
        const float near = dbToGain(2 * nearDb), up = 1 - std::exp(-1.f / (.0012f * sr)), down = 1 - std::exp(-1.f / (.022f * sr));
        for (int at = 0; at < n; at += Step) {
            float high[2][Step], all = 0;
            for (int i = 0; i < Step; ++i) {
                const float a = l[at + i], b = r[at + i];
                high[0][i] = split[0].high(a); high[1][i] = split[1].high(b);
                const float e = high[0][i] * high[0][i] + high[1][i] * high[1][i];
                hiss += (e > hiss ? up : down) * (e - hiss);
                all += a * a + b * b;
            }
            all /= Step;
            if (all > 1e-9f && all > .004f * body) {              // a breath and a pause say nothing about the voice
                heard += (float)Step / sr;
                const float pace = (float)Step / (sr * (all > body ? .25f : 1.6f));
                body += std::min(1.f, std::max(pace, (float)Step / (sr * std::min(heard, 1.6f)))) * (all - body);
            }
            const float room = near * body, want = hiss > room && hiss > 1e-12f ? std::pow(room / hiss, .42f) : 1.f, turn = (want - cut) / Step;
            for (int i = 0; i < Step; ++i) { cut += turn; l[at + i] += (cut - 1) * high[0][i]; r[at + i] += (cut - 1) * high[1][i]; }
            cut = want;
        }
    }
};

struct DelayLine {
    std::vector<float> b;
    int w = 0, m = 0;
    void init(int n) { int s = 1; while (s < n + 8) s <<= 1; b.assign((size_t)s, 0.f); m = s - 1; w = 0; }
    void push(float x) { b[(size_t)w] = x; w = (w + 1) & m; }
    float at(int d) const { return b[(size_t)((w - 1 - d) & m)]; }
    float atf(float d) const { int i = (int)d; float f = d - (float)i; return lerp(at(i), at(i + 1), f); }
};

// A close recording has no common space with the player next to it.
// Add the short path from the instrument via the floor, side walls and
// back wall to the two microphones, before the diffuse reverb arrives.
struct EarlyReflections {
    DelayLine l, r;
    int tap[6]{};
    Biquad floorCut, absorption;
    void init(float rate) {
        constexpr float ms[]{4.3f, 6.7f, 10.1f, 13.7f, 18.3f, 21.1f};
        for (int i = 0; i < 6; ++i) tap[i] = (int)std::lround(ms[i] * rate * 0.001f);
        l.init(tap[5]); r.init(tap[5]);
        floorCut.highpass(rate, 175.f);
        absorption.lowpass(rate, 5100.f);
    }
    void run(float* left, float* right, float* outL, float* outR, int n) {
        floorCut.run(left, right, n);
        absorption.run(left, right, n);
        for (int i = 0; i < n; ++i) {
            l.push(left[i]); r.push(right[i]);
            outL[i] += 0.116f*l.at(tap[0]) + 0.081f*r.at(tap[2]) + 0.056f*l.at(tap[5]);
            outR[i] += 0.108f*r.at(tap[1]) + 0.087f*l.at(tap[3]) + 0.061f*r.at(tap[4]);
        }
    }
};

// A guitar or a pad caught by one close pair of microphones stays a strip in
// the middle, where a record has a player on either side. Three short
// all-passes turn the centre of the backing into a side signal of its own:
// equally loud, unrelated in phase, and gone again on a mono speaker.
struct Spread {
    DelayLine line[3];
    int gap[3]{};
    Biquad cut;
    void init(float rate) {
        constexpr float ms[]{2.3f, 5.1f, 9.7f};
        for (int i = 0; i < 3; ++i) { gap[i] = (int)std::lround(ms[i] * rate * 0.001f); line[i].init(gap[i]); }
        cut.highpass(rate, 240.f);
    }
    void run(float* x, int n) {
        cut.run(x, n, 0);
        for (int i = 0; i < n; ++i) {
            float v = x[i];
            for (int k = 0; k < 3; ++k) {
                const float old = line[k].at(gap[k] - 1), in = v + 0.62f * old;
                line[k].push(in);
                v = old - 0.62f * in;
            }
            x[i] = v;
        }
    }
};

// What a small speaker plays of a deep bass are its overtones, and a bare sine down there has none: on a laptop the band
// would be left without a bass. The second and the third are added wherever a bass lacks them, so quietly that on big
// speakers the same tone only gets fuller.
struct Chest {
    Biquad under, own[3], cut;
    float loud = 0, has = 0, add = 0, up = 0, down = 0, ease = 0;
    void init(float sr) {
        under.lowpass(sr, 72, .6f);
        own[0].highpass(sr, 104, .54f), own[1].highpass(sr, 104, 1.31f), own[2].lowpass(sr, 240, .707f);
        cut.highpass(sr, 72, .707f);
        up = 1 - std::exp(-1 / (.004f * sr)), down = 1 - std::exp(-1 / (.05f * sr)), ease = 1 - std::exp(-1 / (.012f * sr));
    }
    void run(float* l, float* r, int n) {
        float deep[kBlock], body[kBlock], more[kBlock], most = 0;
        for (int i = 0; i < n; ++i) deep[i] = body[i] = .5f * (l[i] + r[i]);
        under.run(deep, n, 0);
        for (auto& q : own) q.run(body, n, 0);
        for (int i = 0; i < n; ++i) {
            const float x = std::fabs(deep[i]), y = std::fabs(body[i]);
            loud += (x > loud ? up : down) * (x - loud);
            has += (y > has ? up : down) * (y - has);
            add += ease * (std::max(0.f, .7f * loud - has) - add);
            const float u = loud > 1e-5f ? clampf(deep[i] / loud, -1.1f, 1.1f) : 0.f;
            more[i] = add * (2 * u * u - 1 + .6f * u * (4 * u * u - 3));
            most = std::max(most, add);
        }
        if (loud < 1e-9f) loud = has = add = 0;
        if (most < 1e-6f && cut.atRest()) return;
        cut.run(more, n, 0);
        for (int i = 0; i < n; ++i) l[i] += more[i], r[i] += more[i];
    }
};

// A worn tape. The capstan drags and catches up twice in four seconds, the reels tremble a little faster.
// The pitch bends with them, by a third of a semitone at the most.
struct Tape {
    DelayLine l, r;
    float sr = 48000, amount = 0, drag = 0, reel = 0, shake = 0;
    void init(float rate) { sr = rate; l.init((int)(rate * 0.03f)); r.init((int)(rate * 0.03f)); }
    void run(float* left, float* right, int n, float want) {
        if (want <= 1e-4f && amount <= 1e-4f) { amount = 0; return; }
        const float step = (want - amount) / (float)n, long1 = 0.0039f * sr, long2 = 0.0029f * sr, brief = 0.00006f * sr;
        for (int i = 0; i < n; ++i) {
            amount += step;
            drag += 0.52f / sr; if (drag >= 1) drag -= 1;
            reel += 0.19f / sr; if (reel >= 1) reel -= 1;
            shake += 6.1f / sr; if (shake >= 1) shake -= 1;
            const float path = amount * (long1 * (1 + std::sin(2 * kPi * drag)) + long2 * (1 + std::sin(2 * kPi * reel)) + brief * (1 + std::sin(2 * kPi * shake)));
            l.push(left[i]); r.push(right[i]);
            left[i] = l.atf(path); right[i] = r.atf(path);
        }
    }
};

// How evenly a record is filled. Three bands are pulled towards their own running average: the wall of a loud record
// rises between the strokes and the strokes give way to it. Below zero a band opens up instead. All zeros leave
// the sound untouched.
struct Press {
    static constexpr int Bands = 3;
    float sr = 48000, blend = 0, age = 0;
    float a1[2]{}, a2[2]{}, a3[2]{}, z[2][3][6]{};
    float quick[Bands]{}, slow[Bands]{}, after[Bands]{}, gain[Bands]{1, 1, 1};
    void init(float rate) {
        sr = rate;
        for (int e = 0; e < 2; ++e) {
            const float w = std::tan(kPi * (e ? 2000.f : 160.f) / sr);
            a1[e] = 1.f / (1.f + w * (w + 1.4142136f)); a2[e] = w * a1[e]; a3[e] = w * a2[e];
        }
    }
    // A fourth-order split: the two halves add up to the input with its phase turned.
    void split(float* s, int e, float in, float& low, float& high) const {
        auto step = [&](float x, float* m, float& up) {
            const float v3 = x - m[1], v1 = a1[e] * m[0] + a2[e] * v3, v2 = m[1] + a2[e] * m[0] + a3[e] * v3;
            m[0] = 2 * v1 - m[0]; m[1] = 2 * v2 - m[1];
            up = x - 1.4142136f * v1 - v2;
            return v2;
        };
        float up, rest;
        const float down = step(in, s, up);
        low = step(down, s + 2, rest);
        step(up, s + 4, high);
    }
    void run(float* left, float* right, int n, const float* want) {
        float most = 0;
        for (int b = 0; b < Bands; ++b) most = std::max(most, std::fabs(want[b]));
        // Splitting turns the phase. Half of the split sound over half of the untouched one cancels both edges of the bands,
        // the body and the presence of the whole record. So it is one or the other, and the way between them is short.
        const float to = most > 1e-3f ? 1.f : 0.f;
        if (to <= 0 && blend <= 0) {
            if (age > 0) { const float rate = sr; *this = {}; init(rate); }
            return;
        }
        alignas(16) float part[2][Bands][kBlock];
        float power[Bands]{};
        for (int c = 0; c < 2; ++c) {
            const float* in = c ? right : left;
            for (int i = 0; i < n; ++i) {
                float low, rest, a, b, mid, high;
                split(z[c][0], 0, in[i], low, rest);
                split(z[c][1], 1, rest, mid, high);
                split(z[c][2], 1, low, a, b);          // the lows turn their phase like the other two
                part[c][0][i] = a + b; part[c][1][i] = mid; part[c][2][i] = high;
            }
            for (int b = 0; b < Bands; ++b) for (int i = 0; i < n; ++i) power[b] += part[c][b][i] * part[c][b][i];
        }
        const float t = (float)n / sr, up = 1 - std::exp(-t / .003f), down = 1 - std::exp(-t / .055f);
        // The average starts with the first sound and hurries after an entrance that follows a silence.
        if (age > 0 || power[0] + power[1] + power[2] > 1e-6f * (float)n) age += t;
        const float young = age > 0 ? t / age : 1.f, rush = 1 - std::exp(-t / .1f);
        const float soon = std::max(young, 1 - std::exp(-t / .7f)), later = std::max(young, 1 - std::exp(-t / 3.5f));
        const float path = t / .04f, step = clampf(to - blend, -path, path) / (float)n;
        for (int b = 0; b < Bands; ++b) {
            const float p = power[b] / (float)(2 * n) + 1e-12f;
            quick[b] += (p > quick[b] ? up : down) * (p - quick[b]);
            const float chase = quick[b] > 30 * slow[b] ? std::max(rush, soon) : soon;
            slow[b] += (p > slow[b] ? chase : later) * (p - slow[b]);
            const float apart = 10 * std::log10((quick[b] + 1e-12f) / (slow[b] + 1e-12f));
            float db = clampf(-want[b] * apart, -12, 11);
            if (apart < 0) db *= clampf((apart + 42) / 14, 0, 1);      // silence stays silent
            const float lost = clampf(10 * std::log10((slow[b] + 1e-12f) / (after[b] + 1e-12f)), -5, 5);
            const float next = dbToGain(db + lost), turn = (next - gain[b]) / (float)n;
            float g = gain[b];
            for (int i = 0; i < n; ++i) { g += turn; part[0][b][i] *= g; part[1][b][i] *= g; }
            gain[b] = next;
            const float q = p * dbToGain(2 * db);
            after[b] += (q > after[b] ? chase : later) * (q - after[b]);
        }
        for (int i = 0; i < n; ++i) {
            blend += step;
            left[i] = lerp(left[i], part[0][0][i] + part[0][1][i] + part[0][2][i], blend);
            right[i] = lerp(right[i], part[1][0][i] + part[1][1][i] + part[1][2][i], blend);
        }
        if (std::fabs(to - blend) < 1e-4f) blend = to;
    }
};

// A loop lifted off an old record. The band goes through a sampler: nearly mono, a narrow band and rounded peaks.
// The drums and the bass stay outside and stand all the closer.
struct Sampler {
    Biquad low, top, dull;
    float sr = 48000, power = 0, shaped = -1;
    void init(float rate) { sr = rate; }
    void set(float amount) {
        shaped = amount;
        low.highpass(sr, lerp(24, 175, amount), 0.68f);
        top.lowpass(sr, lerp(15000, 4900, amount), 0.62f);
        dull.lowpass(sr, lerp(17000, 7600, amount), 0.9f);
    }
    void run(float* left, float* right, int n, float amount) {
        if (std::fabs(amount - shaped) > 0.004f) set(amount);
        const float narrow = 0.5f * (1 - 0.85f * amount), blend = std::min(1.f, 5 * amount);
        float sum = 0;
        for (int i = 0; i < n; ++i) sum += left[i] * left[i] + right[i] * right[i];
        const float now = sum / (float)(2 * n), t = (float)n / sr;
        power += (1 - std::exp(-t / (now > power ? 0.12f : 1.8f))) * (now - power);
        // The bend stays high above the average: a loop may sound old, never broken.
        const float bend = lerp(9, 5.f, amount) * std::sqrt(power + 1e-8f), lift = 1 + 0.2f * amount;
        alignas(16) float a[2][kBlock];
        for (int i = 0; i < n; ++i) {
            const float m = 0.5f * (left[i] + right[i]), s = narrow * (left[i] - right[i]);
            a[0][i] = m + s; a[1][i] = m - s;
        }
        for (auto& side : a) for (int i = 0; i < n; ++i) side[i] = lift * bend * fastTanh(side[i] / bend);
        low.run(a[0], a[1], n);
        top.run(a[0], a[1], n);
        dull.run(a[0], a[1], n);
        for (int i = 0; i < n; ++i) { left[i] = lerp(left[i], a[0][i], blend); right[i] = lerp(right[i], a[1][i], blend); }
    }
};

struct Chorus {
    DelayLine l, r;
    float ph = 0, sr = 48000;
    float depth = 0, mix = 0, rate = 0.6f;
    void init(float s) { sr = s; l.init((int)(s * 0.05f)); r.init((int)(s * 0.05f)); }
    void run(float* L, float* R, int n) {
        if (mix <= 0.001f) return;
        for (int i = 0; i < n; i++) {
            ph += rate / sr; if (ph >= 1) ph -= 1;
            auto lfo = [&](float p) { p -= std::floor(p); float t = p < 0.5f ? 4 * p - 1 : 3 - 4 * p; return t * (1.5f - 0.5f * t * t); };
            float base = 0.011f * sr, dep = depth * 0.0035f * sr;
            l.push(L[i]); r.push(R[i]);
            float wl = l.atf(base + dep * lfo(ph)), wl2 = l.atf(base * 1.45f + dep * lfo(ph + 0.33f));
            float wr = r.atf(base + dep * lfo(ph + 0.5f)), wr2 = r.atf(base * 1.45f + dep * lfo(ph + 0.83f));
            float dl = L[i], dr = R[i];
            L[i] = dl * (1 - mix * 0.35f) + mix * 0.55f * (wl + 0.6f * wr2);
            R[i] = dr * (1 - mix * 0.35f) + mix * 0.55f * (wr + 0.6f * wl2);
        }
    }
};

// Guitar amplifier: the whole chord runs through one valve stage, as it does in a real amp.
struct Amp {
    // Guitar amplifier: tight low end, two valve stages at four times the rate, tone stack and a closed cabinet.
    float sr = 48000, drive = 0, last[2]{}, z1[2]{}, z2[2]{}, env[2]{};
    float attack = 0, release = 0;
    bool rhythm = false;
    Biquad tight, mid, down1, down2, scoop, bite, cab1, cab2, thump, low, cone, notch;
    void init(float s, float d, bool rhythmGuitar, float top = 0) {
        sr = s; drive = d;
        rhythm = rhythmGuitar;
        // On a high-gain rhythm channel keep the wound string's
        // fundamental from clipping the other strings out of the chord.
        // The cabinet restores the low end after the distortion.
        bool heavy = rhythm && d > 0.4f;
        tight.highpass(sr, heavy ? 138.f : rhythm ? 85.f : 95 + 60 * d, 0.7f);
        mid.peak(sr, heavy ? 1060 : rhythm ? 1400 : 820, heavy ? 4.7f : rhythm ? 2.f : 2 + 3 * d, 0.6f);
        down1.lowpass(sr * 4, 9500, 0.54f);
        down2.lowpass(sr * 4, 9500, 1.31f);
        low.highpass(sr, 72, 0.8f);
        thump.peak(sr, heavy ? 137 : 118, heavy ? 5.2f : 2.5f + 1.5f * d, 1.0f);
        scoop.peak(sr, 430, heavy ? -2.3f : -2.5f - 2.f * d, 0.7f);
        bite.peak(sr, 2700, heavy ? 3.2f : rhythm ? 1.8f : 4.5f, 0.9f);
        cab1.lowpass(sr, rhythm ? 4050 : 4700, 0.9f);
        cab2.lowpass(sr, 6200, 0.7f);
        if (rhythm) {
            // The cone has a presence peak and a narrow cancellation
            // above it. Keep the pick audible without lifting all the fizz.
            cone.peak(sr, 1760, 2.8f, 2.1f);
            notch.peak(sr, 3390, -5.2f, 3.2f);
            attack = 1.f - std::exp(-1.f / (0.0015f * sr));
            release = 1.f - std::exp(-1.f / (0.021f * sr));
        }
        if (top > 0) {
            // A twelve-inch speaker under a close microphone, measured on separated recordings: level from
            // 1 to 4 kHz, then a cliff.
            scoop.peak(sr, 480, -2.6f, 0.8f);
            bite.peak(sr, 0.60f * top, 5.f, 0.75f);
            cone.peak(sr, 1900, 1.2f, 1.6f);
            notch.peak(sr, 0.52f * top, 1.f, 1.8f);
            cab1.lowpass(sr, top, 1.25f);
            cab2.lowpass(sr, 1.06f * top, 0.60f);
        }
    }
    void run(float* L, float* R, int n) {
        tight.run(L, R, n); mid.run(L, R, n);
        float g1 = 1.6f + drive * drive * 52.f, g2 = 1.1f + drive * 3.0f, out = lerp(0.8f, 0.42f, std::sqrt(drive));
        if (rhythm) {
            // A high-gain setting needs enough input to keep the chord
            // saturated after the initial pick transient.
            g1 = 1.6f + drive * drive * (drive > 0.4f ? 92.f : 46.f);
            out *= drive > 0.4f ? 0.76f : 0.96f;
        }
        float u[2][kBlock * 4];
        for (int ch = 0; ch < 2; ch++) {
            float* x = ch ? R : L;
            float p = last[ch], a = z1[ch], b = z2[ch], level = env[ch];
            for (int i = 0; i < n; i++) {
                // Follow the pickup before distortion. Otherwise the two
                // saturating stages turn the hand lifting off the string
                // into a second sustained note between fast strokes.
                float gain = 1.f;
                if (rhythm) {
                    float input = std::fabs(x[i]);
                    level += (input > level ? attack : release) * (input - level);
                    gain = 0.40f + 0.73f * level / (level + 0.009f);
                }
                float in = x[i] * g1;
                for (int k = 1; k <= 4; k++) {
                    float s = p + (in - p) * 0.25f * (float)k, bias = 0.16f;
                    float t = fastTanh(s + bias) - 0.1586f;          // the first valve bends one side more
                    a += 0.42f * (t - a);
                    b += 0.0016f * (a - b);                           // coupling capacitor
                    u[ch][i * 4 + k - 1] = gain * fastTanh((a - b) * g2);
                }
                p = in;
            }
            last[ch] = p; z1[ch] = a; z2[ch] = std::fabs(b) < 1e-15f ? 0 : b;
            env[ch] = level < 1e-15f ? 0 : level;
        }
        for (int i = 0; i < n * 4; i += kBlock) { int m = std::min(kBlock, n * 4 - i); down1.run(u[0] + i, u[1] + i, m); down2.run(u[0] + i, u[1] + i, m); }
        for (int i = 0; i < n; i++) { L[i] = u[0][i * 4 + 3] * out; R[i] = u[1][i * 4 + 3] * out; }
        low.run(L, R, n); thump.run(L, R, n); scoop.run(L, R, n); bite.run(L, R, n); cab1.run(L, R, n); cab2.run(L, R, n);
        if (rhythm) { cone.run(L, R, n); notch.run(L, R, n); }
    }
};

struct EchoDelay {  // ping-pong echo in time with the music
    DelayLine l, r;
    float time = 24000, target = 24000, fb = 0.4f, lpL = 0, lpR = 0, hpL = 0, hpR = 0, sr = 48000, tone = 0.35f;
    void init(float s) { sr = s; l.init((int)(s * 2.2f)); r.init((int)(s * 2.2f)); }
    void set(float seconds, float feedback, float t) { target = clampf(seconds * sr, 200, 2.1f * sr); fb = feedback; tone = t; }
    void run(const float* inL, const float* inR, float* outL, float* outR, int n) {
        for (int i = 0; i < n; i++) {
            time += 0.00025f * (target - time);
            float a = l.atf(time), b = r.atf(time);
            lpL += tone * (a - lpL); lpR += tone * (b - lpR);
            hpL += 0.02f * (lpL - hpL); hpR += 0.02f * (lpR - hpR);
            float ya = lpL - hpL, yb = lpR - hpR;
            l.push(guard(0.6f * (inL[i] + inR[i]) + fb * yb));
            r.push(guard(fb * ya + 0.15f * inR[i]));
            outL[i] += ya; outR[i] += yb;
        }
    }
};

// Feedback delay network, diffused at the input and slowly modulated. Every line is longer than a block,
// so whole blocks are read, mixed and written back at once.
struct Reverb {
    static constexpr int N = 12;
    std::vector<float> d[N];
    int size_ = 0, w = 0;
    DelayLine pre, ap[4];
    float len[N]{}, g[N]{}, lp[N]{}, modNow[N]{}, damp = 0.4f, ph = 0, sr = 48000;
    int apLen[4]{}, predelay = 0;
    float hpL = 0, hpR = 0;
    void init(float s, float size, float decay, float dampHz, float preMs) {
        sr = s;
        static const float base[N] = {1103, 1277, 1433, 1601, 1789, 1973, 2179, 2393, 2633, 2903, 3209, 3547};
        size_ = 1;
        while (size_ < (int)(3547 * size * s / 48000) + 200) size_ <<= 1;
        for (auto& x : d) x.assign((size_t)size_ + kBlock + 2, 0.f);
        pre.init((int)(0.13f * s));
        static const int a[4] = {241, 379, 557, 683};
        for (int i = 0; i < 4; i++) { apLen[i] = (int)((float)a[i] * s / 48000); ap[i].init(apLen[i] + 4); }
        for (int i = 0; i < N; i++) len[i] = std::max((float)kBlock * 2, base[i] * size * s / 48000);
        set(decay, dampHz, preMs);
    }
    void set(float decay, float dampHz, float preMs) {
        for (int i = 0; i < N; i++) g[i] = std::pow(10.f, -3.f * len[i] / (decay * sr));
        damp = 1 - std::exp(-2 * kPi * dampHz / sr);
        predelay = (int)(clampf(preMs, 0, 120) * 0.001f * sr);
    }
    void run(const float* inL, const float* inR, float* outL, float* outR, int n) {
        float x[kBlock], sd[kBlock], o[N][kBlock], sum[kBlock]{}, L[kBlock]{}, R[kBlock]{};
        for (int i = 0; i < n; i++) {
            pre.push(0.5f * (inL[i] + inR[i]));
            float v = pre.at(predelay);
            for (int k = 0; k < 4; k++) { float dl = ap[k].at(apLen[k]), u = v - 0.62f * dl; ap[k].push(u); v = dl + 0.62f * u; }
            x[i] = 0.5f * v;
            sd[i] = 0.175f * (inL[i] - inR[i]);
        }
        ph += (float)n * 0.31f / sr;
        if (ph >= 1) ph -= 1;
        int mask = size_ - 1;
        for (int k = 0; k < N; k++) {
            float to = k % 3 == 0 ? 6.f * (1 + std::sin(2 * kPi * (ph + 0.07f * (float)k))) : 0.f, from = modNow[k];
            modNow[k] = to;
            float gk = g[k], z = lp[k];
            const float* b = d[k].data();
            if (k % 3 == 0) {
                for (int i = 0; i < n; i++) {
                    float at = len[k] + from + (to - from) * (float)i / (float)n;
                    int q = (int)at;
                    float fr = at - (float)q, a0 = b[(w + i - q) & mask], a1 = b[(w + i - q - 1) & mask];
                    z += damp * (a0 + (a1 - a0) * fr - z);
                    o[k][i] = z * gk;
                }
            } else {
                int r0 = (w - (int)len[k]) & mask;              // the guard behind the end makes the block contiguous
                const float* s = b + r0;
                for (int i = 0; i < n; i++) { z += damp * (s[i] - z); o[k][i] = z * gk; }
            }
            lp[k] = std::fabs(z) < 1e-15f ? 0 : z;
            for (int i = 0; i < n; i++) sum[i] += o[k][i];
            float sg = (k & 2) ? 1.f : -1.f;
            float* side = (k & 1) ? R : L;
            for (int i = 0; i < n; i++) side[i] += sg * o[k][i];
        }
        for (int i = 0; i < n; i++) sum[i] *= 2.f / N;
        for (int k = 0; k < N; k++) {
            float* b = d[k].data();
            const float* s = o[(k + 5) % N];
            float sg = (k & 1) ? 1.f : -1.f, in[kBlock];
            for (int i = 0; i < n; i++) in[i] = s[i] - sum[i] + x[i] + sg * sd[i];
            int first = std::min(n, size_ - w);
            std::memcpy(b + w, in, sizeof(float) * (size_t)first);
            if (first < n) std::memcpy(b, in + first, sizeof(float) * (size_t)(n - first));
            if (w < kBlock) std::memcpy(b + size_ + w, b + w, sizeof(float) * (size_t)std::min(n, kBlock - w));
            if (first < n) std::memcpy(b + size_, b, sizeof(float) * (size_t)(n - first));
        }
        w = (w + n) & mask;
        for (int i = 0; i < n; i++) {
            hpL += 0.012f * (L[i] - hpL); hpR += 0.012f * (R[i] - hpR);
            outL[i] += (L[i] - hpL) * 0.48f; outR[i] += (R[i] - hpR) * 0.48f;
        }
    }
};

// The last stage: no peak passes the ceiling, not even one that only appears between two samples when a converter draws
// the curve through them. It sees 2 ms ahead and turns down in a straight line, so it stays inaudible.
struct Limiter {
    static constexpr int S = 16, A = 5, Taps = 12;       // peaks are found per 16 frames, the gain is an average over five of them
    static constexpr int Delay = S * (A + 1);
    DelayLine l, r;
    float between[3][Taps]{}, past[2][Taps]{};
    float rel = 0, ceil = 0.89f, gain = 1, up = 1, last = 1, need = 1, asked[A]{1, 1, 1, 1, 1}, calm[A]{1, 1, 1, 1, 1};
    int at_ = 0;
    void init(float s, float ceilingDb) {
        l.init(Delay + 8); r.init(Delay + 8);
        rel = 1 - std::exp(-(float)S / (0.12f * s));
        ceil = dbToGain(ceilingDb);
        for (int p = 0; p < 3; ++p) {
            float sum = 0;
            for (int k = 0; k < Taps; ++k) {
                const float x = (float)k - 5.f - .25f * (float)(p + 1), w = std::cos(kPi * x / (float)(Taps + 1));
                sum += between[p][k] = std::sin(kPi * x) / (kPi * x) * w * w;
            }
            for (float& c : between[p]) c /= sum;
        }
    }
    // The highest point of the curve through these samples and the eleven before them.
    float top(const float* x, float* old) const {
        float y[Taps + S], most = 0;
        std::memcpy(y, old, sizeof(float) * Taps);
        std::memcpy(y + Taps, x, sizeof(float) * S);
        std::memcpy(old, x + S - Taps, sizeof(float) * Taps);
        for (float v : y) most = std::max(most, std::fabs(v));
        if (most < .55f * ceil) return most;
        for (auto& c : between) for (int i = 1; i <= S; ++i) {
            float v = 0;
            for (int k = 0; k < Taps; ++k) v += c[k] * y[i + k];
            most = std::max(most, std::fabs(v));
        }
        return most;
    }
    void run(float* L, float* R, int n) {
        for (int at = 0; at < n; at += S) {
            const float pk = std::max(top(L + at, past[0]), top(R + at, past[1])), now = pk > ceil ? ceil / pk : 1.f;
            // What the end of a section has to be: low enough for the peaks on both sides of it.
            asked[at_] = std::min({now, need, last});
            last = need; need = now;
            float least = 1;
            for (float v : asked) least = std::min(least, v);
            up = std::min(least, up + rel * (1 - up));
            calm[at_] = up;
            at_ = (at_ + 1) % A;
            float to = 0;
            for (float v : calm) to += v;
            to /= A;
            const float step = (to - gain) / S;
            for (int i = at; i < at + S; i++) {
                gain += step;
                l.push(L[i]); r.push(R[i]);
                L[i] = clampf(l.at(Delay) * gain, -ceil, ceil);
                R[i] = clampf(r.at(Delay) * gain, -ceil, ceil);
            }
            gain = to;
        }
    }
};

}  // namespace mg
