// Small shared pieces: deterministic random numbers and helpers.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace mg {

constexpr float kPi = 3.14159265358979f;
constexpr int kBlock = 64;  // frames rendered at once; events still start on the exact frame

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float clamp01(float x) { return clampf(x, 0.f, 1.f); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float dbToGain(float db) { return std::pow(10.f, db * 0.05f); }
inline float midiToHz(float m) { return 440.f * std::exp2((m - 69.f) / 12.f); }
inline int mod(int a, int n) { int r = a % n; return r < 0 ? r + n : r; }

inline uint64_t mix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}
inline uint64_t hashStr(std::string_view s) {
    uint64_t h = 1469598103934665603ull;
    for (char c : s) h = (h ^ (uint8_t)c) * 1099511628211ull;
    return mix64(h);
}
inline uint64_t combine(uint64_t a, uint64_t b) { return mix64(a ^ (b * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull)); }

struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed = 1) : s(mix64(seed)) {}
    uint64_t next() { s += 0x9E3779B97F4A7C15ull; return mix64(s); }
    float f() { return (float)(next() >> 40) * (1.f / 16777216.f); }
    int i(int n) { return n <= 1 ? 0 : (int)(next() % (uint64_t)n); }
    bool chance(float p) { return f() < p; }
    float range(float a, float b) { return a + (b - a) * f(); }
    float gauss() { return (f() + f() + f() + f() - 2.f) * 1.7320508f; }  // close enough to normal, never wild
    template <class V> const auto& pick(const V& v) { return v[(size_t)i((int)v.size())]; }
};

// A choice that hardly ever changes when the weights change a little: every candidate keeps its own
// fixed luck (Gumbel noise from its identity), so moving a slider swaps as few things as possible.
struct Lottery {
    uint64_t seed;
    float best = -1e30f;
    int winner = -1;
    int n = 0;
    explicit Lottery(uint64_t s) : seed(s) {}
    void add(uint64_t identity, float weight) {
        int idx = n++;
        if (weight <= 0.f) return;
        Rng r(combine(seed, identity));
        float u = clampf(r.f(), 1e-6f, 1.f - 1e-6f);
        float score = std::log(weight) - std::log(-std::log(u));
        if (score > best) { best = score; winner = idx; }
    }
};

// The course of a drum stroke: gain in dB at 5, 25, 60, 110 and 190 ms, for the bands below 110, 250, 700, 2000 and
// 5000 Hz and the one above.
using Contour = int8_t[5][6];

}  // namespace mg
