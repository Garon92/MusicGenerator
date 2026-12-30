// How loud every player of a song is before the automatic gain, in LUFS while he plays. Built by build.sh.
//   stem BANK SECONDS SEEDS MIX...       a line for every song: what each genre has in it (a wrote it, b and c joined)
//   TABLE=1 stem BANK SECONDS SEEDS ...  a line for every player with how much he plays, for tables.py
// SEEDS is one number or a range such as 5-6, a MIX is "house" or "metal:55,rap:45".
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "engine.h"
using namespace mg;

namespace mg {
// Called by the engine that build.sh has prepared: part, genre, the sound of a block, the faders of both sides and the tone of the desk.
std::function<void(int, int, const float*, const float*, float, float, int, const MixState::Tone&)> gStem;
}

namespace {
struct Filter {
    double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    double run(double x) {
        const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1, x1 = x, y2 = y1, y1 = y;
        return y;
    }
};
// ITU-R BS.1770 at 48 kHz, the power of every .4 s.
struct Gauge {
    static constexpr Filter head{1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, .73248077421585};
    static constexpr Filter low{1, -2, 1, -1.99004745483398, .99007225036621};
    Filter shelf[2] = {head, head}, pass[2] = {low, low};
    Biquad desk[5];
    std::vector<double> windows;
    double sum = 0;
    int count = 0;
    // The desk gives everybody but the singers the tone of the genre, so that is how they are heard.
    void add(const float* left, const float* right, float gl, float gr, int n, const MixState::Tone* tone) {
        float l[kBlock], r[kBlock];
        for (int i = 0; i < n; ++i) l[i] = left[i] * gl, r[i] = right[i] * gr;
        if (tone) for (int k = 0; k < 5; ++k) shadeWith(desk[k], k, 48000, tone->db[k]), desk[k].run(l, r, n);
        for (int i = 0; i < n; ++i) {
            const double a = pass[0].run(shelf[0].run(l[i])), b = pass[1].run(shelf[1].run(r[i]));
            sum += a * a + b * b;
            if (++count == 19200) windows.push_back(sum / count), sum = 0, count = 0;
        }
    }
};
using Windows = std::vector<double>;
double decibels(double power) { return -.691 + 10 * std::log10(power + 1e-12); }
// The mean of the windows in which somebody plays, and how many of them there are.
std::pair<double, double> gated(const Windows& w) {
    const double top = w.empty() ? 0 : *std::max_element(w.begin(), w.end());
    double sum = 0;
    int n = 0;
    for (const double x : w) if (x > top * .02 && x > 1e-7) sum += x, ++n;
    return {n ? sum / n : 0, w.empty() ? 0 : (double)n / (double)w.size()};
}
void join(Windows& to, const Windows& from) {
    if (to.size() < from.size()) to.resize(from.size());
    for (size_t i = 0; i < from.size(); ++i) to[i] += from[i];
}
const char* const kNames[] = {"kick", "snare", "hats", "cym", "perc", "bass", "comp", "comp2", "pad", "arp", "lead", "counter", "stab", "tex", "riser", "impact", "timp", "voice"};
std::string job(int part) {
    return part < 5 || part == 16 ? "drums" : part == 5 ? "bass" : part == 17 ? "voice" : part == 10 || part == 11 ? "tune" : part >= 13 ? "" : "body";
}
Settings parse(const std::string& text) {
    Settings s;
    for (size_t i = 0; i < text.size();) {
        const size_t end = std::min(text.find(',', i), text.size()), colon = std::min(text.find(':', i), end);
        s.styles.push_back({styleIndex(text.substr(i, colon - i)), colon < end ? (float)std::atof(text.c_str() + colon + 1) / 100 : 1.f});
        i = end + 1;
    }
    return s;
}
// How hard, how long, how high and how often everybody plays, read from the notes of the same song.
struct Played { double hit = 0, hold = 0, seconds = 0, key = 0, notes = 0, strokes = 0; int patch = -1; float gain = 0, low = 0, high = 0; MixState::Tone tone; std::string bank; };
std::map<std::pair<int, int>, Played> read(const Settings& s, uint64_t seed, double seconds) {
    std::map<std::pair<int, int>, Played> all;
    std::map<int, float> gain;
    std::map<int, ChannelSet> desk;
    Composer c(seed);
    c.set(s);
    for (double at = 0; at < seconds;) {
        const BarOut o = c.next();
        const double beat = 60 / o.bpm;
        for (auto& x : o.sets) gain[x.ch / 2] = x.gain + o.mix.level, desk[x.ch / 2] = x;
        for (auto& x : o.autos) if (x.kind == AutoKind::Gain) gain[x.chan] = x.value + o.mix.level;
        std::map<std::pair<int, int>, std::vector<float>> on;
        for (auto& n : o.notes) {
            const std::pair key{n.ch / 2, (int)n.guest};
            Played& p = all[key];
            p.hit += n.vel * n.vel, p.hold += n.vel * n.vel * std::min(4., n.dur * beat), p.key += n.key, ++p.notes;
            p.patch = o.info.patch[n.ch / 2], p.tone = toneOf(o.mix);
            on[key].push_back(n.beat);
        }
        for (auto& [key, v] : on) {
            std::sort(v.begin(), v.end());
            for (size_t i = 0; i < v.size(); ++i) all[key].strokes += !i || v[i] - v[i - 1] > .05f;
            all[key].seconds += o.beats * beat;
        }
        at += o.beats * beat;
    }
    for (auto& [key, p] : all) p.gain = gain[key.first], p.bank = desk[key.first].bank, p.low = desk[key.first].low, p.high = desk[key.first].high;
    return all;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) return std::fprintf(stderr, "stem BANK SECONDS SEEDS MIX...\n"), 2;
    const std::string bank = argv[1];
    const double seconds = std::atof(argv[2]);
    const char* dash = std::strchr(argv[3], '-');
    const int from = std::atoi(argv[3]), to = dash ? std::atoi(dash + 1) : from;
    for (int a = 4; a < argc; ++a) for (int seed = from; seed <= to; ++seed) {
        const Settings s = parse(argv[a]);
        Engine e([&](const std::string& name) {
            std::ifstream f(bank + "/" + name, std::ios::binary);
            return std::vector<uint8_t>{std::istreambuf_iterator<char>(f), {}};
        }, 48000, (uint64_t)seed, 1);
        e.set(s);
        std::map<std::pair<int, int>, Gauge> players;
        gStem = [&](int part, int who, const float* left, const float* right, float gl, float gr, int n, const MixState::Tone& tone) { players[{part, who}].add(left, right, gl, gr, n, part == CVoice ? nullptr : &tone); };
        std::vector<float> out(960);
        for (long k = 0; k < (long)(seconds * 48000); k += 480) e.render(out.data(), 480);
        gStem = nullptr;
        if (std::getenv("TABLE")) {
            auto played = read(s, (uint64_t)seed, seconds);
            for (auto& [key, m] : players) {
                const auto [power, share] = gated(m.windows);
                const Played& p = played[key];
                if (power <= 0 || p.notes <= 3) continue;
                std::printf("%s\t%d\t%s\t%c\t%.1f\t%.2f\t%s\t%.1f\t%.4f\t%.4f\t%.3f\t%.1f\t%.2f\t%s", argv[a], seed, kNames[key.first], "abc"[key.second], decibels(power), share,
                    p.patch < 0 ? "-" : patches()[(size_t)p.patch].id, p.gain, p.hit / p.seconds, p.hold / p.seconds, p.strokes / p.seconds, p.key / p.notes, p.notes / p.strokes, p.bank.c_str());
                std::printf("\t%.1f\t%.1f", p.low, p.high);
                for (const float x : p.tone.db) std::printf("\t%.1f", x);
                std::printf("\n");
            }
        } else {
            std::map<std::string, Windows> sums;
            for (auto& [key, m] : players) {
                join(sums["all"], m.windows);
                if (const std::string what = job(key.first); !what.empty()) join(sums[what + "." + "abc"[key.second]], m.windows);
            }
            std::printf("%-40s %d ", argv[a], seed);
            for (auto& [what, w] : sums) if (const auto [power, share] = gated(w); power > 0) std::printf(" %s %.1f%s", what.c_str(), decibels(power), share < .5 ? "*" : "");
            std::printf("\n");
        }
        std::fflush(stdout);
    }
}
