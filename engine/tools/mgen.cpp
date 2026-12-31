// Renders music on a computer: mgen --styles house:70,swing:30 --sec 60 --out a.wav [--seed 5] [--bank dir] ...
#include <chrono>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include "engine.h"
using namespace mg;

static std::vector<uint8_t> readAll(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}
static Settings parseSettings(const std::string& list, const std::map<std::string, std::string>& a) {
    Settings s;
    size_t at = 0;
    while (at < list.size()) {
        size_t e = list.find(',', at);
        std::string x = list.substr(at, e == list.npos ? e : e - at);
        size_t c = x.find(':');
        int i = styleIndex(x.substr(0, c));
        if (i < 0) { fprintf(stderr, "unknown style %s\n", x.c_str()); exit(2); }
        s.styles.push_back({i, c == x.npos ? 1.f : std::stof(x.substr(c + 1))});
        if (e == list.npos) break;
        at = e + 1;
    }
    auto f = [&](const char* k, float& v) { auto it = a.find(k); if (it != a.end()) v = std::stof(it->second); };
    auto n = [&](const char* k, int& v) { auto it = a.find(k); if (it != a.end()) v = std::stoi(it->second); };
    f("bpm", s.bpm); n("mood", s.mood); n("rhythm", s.rhythm); n("morph", s.morphBars); n("key", s.key); n("mode", s.mode); n("metre", s.metre);
    static const char* T[] = {"energy", "dance", "acoustic", "harmony", "melody", "density", "valence", "improv"};
    for (int i = 0; i < TraitCount; i++) f(T[i], s.traits[i]);
    f("variety", s.variety); f("surprise", s.surprise); f("reverb", s.reverb); f("bass", s.bass); f("swing", s.swing);
    return s;
}
static void writeWav(const std::string& p, const std::vector<float>& x, int sr) {
    std::ofstream f(p, std::ios::binary);
    uint32_t bytes = (uint32_t)x.size() * 2, rate = (uint32_t)sr, br = rate * 4, sixteen = 16, riff = 36 + bytes;
    uint16_t one = 1, two = 2, four = 4, bits = 16;
    f.write("RIFF", 4); f.write((char*)&riff, 4); f.write("WAVEfmt ", 8); f.write((char*)&sixteen, 4); f.write((char*)&one, 2); f.write((char*)&two, 2);
    f.write((char*)&rate, 4); f.write((char*)&br, 4); f.write((char*)&four, 2); f.write((char*)&bits, 2); f.write("data", 4); f.write((char*)&bytes, 4);
    std::vector<int16_t> s(x.size());
    for (size_t i = 0; i < x.size(); i++) s[i] = (int16_t)std::lround(clampf(x[i], -1, 1) * 32767);
    f.write((char*)s.data(), bytes);
}

int main(int argc, char** argv) {
    std::map<std::string, std::string> a;
    for (int i = 1; i + 1 < argc; i += 2) a[std::string(argv[i]).substr(2)] = argv[i + 1];
    std::string bank = a.count("bank") ? a["bank"] : "app/src/main/assets/bank";
    int sr = a.count("sr") ? std::stoi(a["sr"]) : 48000;
    for (auto& e : styleErrors()) fprintf(stderr, "style data: %s\n", e.c_str());
    if (a.count("list")) { for (auto& s : styles()) printf("%s\t%s\t%s\n", s.id.c_str(), s.name.c_str(), s.family.c_str()); return 0; }
    ReadFile read = [&](const std::string& n) { return readAll(bank + "/" + n); };

    if (a.count("tune")) {        // is every note of every pitched instrument in tune? (autocorrelation around the wanted period)
        BankStore store(read, 6);
        for (auto& p : patches()) {
            std::string f = p.fam;
            if (f == "drums" || f == "perc" || f == "fx") continue;
            auto data = p.bank ? store.wait(p.bank) : nullptr;
            printf("%-14s", p.id);
            for (int k = p.lo; k <= p.hi; k += 3) {
                std::vector<float> L(sr, 0.f), R(sr, 0.f);
                Voice v; Note x; x.key = (float)k; x.vel = 0.7f; x.gate = sr;
                Patch q = p; q.vib = 0;
                v.start(x, q, data, 0, 0, (float)sr, 5);
                for (int i = 0; i + 64 <= sr && v.active; i += 64) v.render(&L[i], &R[i], 64, 1);
                for (int i = 0; i < sr; i++) L[i] += R[i];
                float T = sr / midiToHz((float)k); int from = sr / 5, n = (int)std::max(8 * T, 2400.f); double best = -2; float at = T;
                for (float c = -80; c <= 80; c += 4) {
                    float t = T * std::exp2(-c / 1200) * 3; int ti = (int)t; float fr = t - ti; double xy = 0, xx = 0, yy = 0;
                    for (int i = from; i < from + n; i++) { double y = L[i + ti] + fr * (L[i + ti + 1] - L[i + ti]); xy += L[i] * y; xx += L[i] * L[i]; yy += y * y; }
                    double r = xy / std::sqrt(xx * yy + 1e-12);
                    if (r > best) best = r, at = c;
                }
                printf(" %d:%+.0f%s", k, at, best < 0.8 ? "?" : "");
            }
            printf("\n");
        }
        return 0;
    }
    if (a.count("kits")) {        // loudness of the single drums of every kit
        BankStore store(read, 6);
        static const int K[] = {36, 38, 40, 37, 39, 42, 44, 46, 51, 49, 45, 50};
        printf("%-12s", ""); for (int k : K) printf("%14d", k); printf("\n");
        for (std::string b : {"kit_rock.mgi", "kit_jazz.mgi", "kit_brush.mgi", "syn:909:1", "syn:808:1", "syn:trap:1", "syn:techno:1", "syn:deep:1", "syn:trance:1", "syn:dnb:1", "syn:dub:1", "syn:lofi:1", "syn:wave:1", "syn:electro:1", "syn:garage:1", "syn:chip:1", "perc.mgi"}) {
            if (b.rfind("syn", 0) != 0) b = b.substr(0, b.find('.'));
            auto data = store.wait(b);
            printf("%-12s", b.c_str());
            if (!data) { printf(" missing\n"); continue; }
            Patch p = patches()[(size_t)patchIndex("drums")];
            for (int k : K) {
                std::vector<float> L(sr, 0.f), R(sr, 0.f);
                Voice v; Note x; x.key = (float)k; x.vel = 0.75f; x.gate = sr;
                v.start(x, p, data, 0, 0, (float)sr, 5);
                if (!v.active) { printf("%14s", "-"); continue; }
                for (int f = 0; f + 64 <= sr && v.active; f += 64) v.render(&L[f], &R[f], 64, 1);
                float pk = 0; for (float y : L) pk = std::max(pk, std::fabs(y));
                Biquad kl, kh; kl.highpass((float)sr, 60, 0.6f); kh.shelf((float)sr, 1500, 4, true);
                kl.run(L.data(), R.data(), sr); kh.run(L.data(), R.data(), sr);
                double e = 0; for (int i = 0; i < sr * 2 / 5; i++) e += L[i] * L[i] + R[i] * R[i];
                printf("%7.1f (%.2f)", -0.691 + 10 * std::log10(e / (sr * 0.4) + 1e-12), pk);
            }
            printf("\n");
        }
        return 0;
    }
    if (a.count("calibrate")) {   // loudness of every patch playing a typical phrase
        BankStore store(read, 6);
        for (size_t i = 0; i < patches().size(); i++) {
            const Patch& p = patches()[i];
            std::string b = p.bank ? p.bank : "";
            auto data = b.empty() ? nullptr : store.wait(b);
            bool drum = std::string(p.fam) == "drums" || std::string(p.fam) == "perc" || std::string(p.fam) == "fx";
            if (drum) continue;
            Chord c = parseRoman("I7"); c.seventh = 11;
            int lo = std::max(p.lo, p.mono ? p.lo : 48);
            std::vector<int> notes = p.mono ? std::vector<int>{(p.lo + p.hi) / 2 - (std::string(p.fam) == "bass" ? 6 : 0)} : voiceChord(c, p.voicing, p.size, lo, std::min(p.hi, 79), {});
            std::vector<float> L(sr * 4, 0.f), R(sr * 4, 0.f);
            float dur = p.a > 0.2f ? 2.f : 0.45f, gap = p.a > 0.2f ? 2.f : 0.5f;
            for (int k = 0; k * gap < 3.9f; k++) for (int n : notes) {
                Voice v; Note x; x.key = (float)(n + (p.mono ? (k % 4) * 2 : 0)); x.vel = 0.7f; x.gate = (int64_t)(dur * sr);
                v.start(x, p, data, (uint32_t)k, 0, (float)sr, (uint64_t)(k * 100 + n));
                for (int f = (int)(k * gap * sr); f + 64 <= sr * 4 && v.active; f += 64) v.render(&L[f], &R[f], 64, 1);
            }
            Biquad hp, ls, mp, hs, kl, kh; Amp amp; Compressor co; float f = (float)sr;
            if (p.hp > 0) hp.highpass(f, p.hp, 0.65f);
            if (p.lowDb != 0) ls.shelf(f, 110, p.lowDb, false);
            if (p.midDb != 0) mp.peak(f, p.midHz, p.midDb, 0.8f);
            if (p.highDb != 0) hs.shelf(f, 5000, p.highDb, true);
            if (p.amp > 0) amp.init(f, p.amp, !p.mono);
            co.set(f, -20, 1.f + 3.f * p.comp, 8, 120, 2.5f * p.comp);
            kl.highpass(f, 60, 0.6f); kh.shelf(f, 1500, 4, true);
            double e = 0; float pk = 0; int cnt = 0;
            for (int q = 0; q + 64 <= sr * 4; q += 64) {
                float *l = &L[q], *r = &R[q];
                hp.run(l, r, 64); if (p.amp > 0) amp.run(l, r, 64); ls.run(l, r, 64); mp.run(l, r, 64); hs.run(l, r, 64);
                if (p.sat > 0) { float g = 1 + 5 * p.sat, o = 1.f / (1 + 2.2f * p.sat); for (int k = 0; k < 64; k++) l[k] = fastTanh(l[k] * g) * o, r[k] = fastTanh(r[k] * g) * o; }
                if (p.comp > 0) co.run(l, r, 64);
                for (int k = 0; k < 64; k++) pk = std::max({pk, std::fabs(l[k]), std::fabs(r[k])});
                kl.run(l, r, 64); kh.run(l, r, 64);
                if (q > (p.a > 0.2f ? sr : 0)) for (int k = 0; k < 64; k++) e += l[k] * l[k] + r[k] * r[k], cnt++;
            }
            float lufs = -0.691f + 10 * std::log10((float)(e / std::max(1, cnt)) + 1e-12f);
            float ref = std::string(p.fam) == "bass" ? -20.f : -20.f;
            printf("{\"%s\", %.1ff},  // %.1f LUFS, peak %.2f\n", p.id, clampf(ref - lufs, -24, 24), lufs, pk);
        }
        return 0;
    }

    Engine e(read, sr, a.count("seed") ? std::stoull(a["seed"]) : 1, 6);
    // The same four faders as the player. --levels "0=100,0,0,0;8=100,100,100,100"
    struct Mix { double time; int drums, bass, backing, lead; };
    std::vector<Mix> mixes;
    if (a.count("levels")) {
        std::istringstream input(a["levels"]);
        std::string row;
        while (std::getline(input, row, ';')) {
            std::istringstream data(row);
            Mix m{};
            char eq, c1, c2, c3;
            if (!(data >> m.time >> eq >> m.drums >> c1 >> m.bass >> c2 >> m.backing >> c3 >> m.lead)
                || eq != '=' || c1 != ',' || c2 != ',' || c3 != ',' || !(data >> std::ws).eof()
                || !std::isfinite(m.time) || m.time < 0 || (!mixes.empty() && m.time <= mixes.back().time)
                || std::min({m.drums, m.bass, m.backing, m.lead}) < 0
                || std::max({m.drums, m.bass, m.backing, m.lead}) > 150) {
                fprintf(stderr, "expected --levels 'seconds=drums,bass,backing,lead;...' (ascending times, 0..150)\n");
                return 2;
            }
            mixes.push_back(m);
        }
        if (mixes.empty()) return 2;
    }
    if (a.count("tweak")) { std::string t = a["tweak"]; size_t at = 0; while (at < t.size()) { size_t c = t.find('=', at); kTweak[std::stoi(t.substr(at, c - at))] = std::stof(t.substr(c + 1)); at = t.find(',', at); if (at == t.npos) break; at++; } }
    if (a.count("only")) kOnly = a["only"][0];
    if (a.count("lineup")) kLineUp = std::stoi(a["lineup"]);          // listens to one line-up of a genre (engine/src/lineups.inc)
    if (a.count("voices")) e.sing(a["voices"] != "0");
    if (a.count("solo")) { uint32_t m = 0; std::string t = a["solo"]; size_t at = 0; while (at < t.size()) { m |= 1u << std::stoi(t.substr(at)); at = t.find(',', at); if (at == t.npos) break; at++; } e.solo(m); }
    std::vector<std::pair<double, Settings>> plan;   // --then "sec=styles" changes the music on the way
    plan.push_back({0, parseSettings(a["styles"], a)});
    if (a.count("then")) {
        std::string t = a["then"];
        size_t at = 0;
        while (at < t.size()) { size_t x = t.find(';', at); std::string q = t.substr(at, x == t.npos ? x : x - at); size_t c = q.find('='); plan.push_back({std::stod(q.substr(0, c)), parseSettings(q.substr(c + 1), {})}); if (x == t.npos) break; at = x + 1; }
    }
    FILE* ev = a.count("events") ? fopen(a["events"].c_str(), "w") : nullptr;
    std::ofstream harmony;
    if (a.count("chords")) {
        harmony.open(a["chords"]);
        if (!harmony) return 2;
        harmony << "seconds\tpiece\tbar\tmetre\tphase\tname\troot\tbass\tmask\tsharps\n";
        harmony.precision(12);
    }
    bool verbose = a.count("v") > 0;
    int lastPiece = -1; char lastSec = 0;
    e.onBar = [&](const BarOut& b, int64_t at) {
        if (harmony.is_open()) {
            for (const auto& ch : b.info.harmony->changes) {
                const double t = (double)at / sr + ch.phase * b.beats * 60.0 / b.bpm;
                harmony << t << '\t' << b.info.piece << '\t' << b.info.pieceBar << '\t' << b.info.metre
                        << '\t' << ch.phase << '\t' << ch.name << '\t' << ch.root << '\t' << ch.bass
                        << '\t' << ch.mask << '\t' << ch.sharps << '\n';
            }
        }
        if (ev) {
            fprintf(ev, "bar\t%.3f\t%d\t%c\t%d\t%.1f\t%.1f\t%s\t%d\t%s\t%.2f\t%c\t%s\n", (double)at / sr, b.info.piece, b.info.section, b.info.bar, b.bpm, b.beats, b.info.chord.c_str(), b.info.key, modeName((Mode)b.info.mode), b.info.energy, b.info.way ? b.info.way : '-', b.info.guest >= 0 ? styles()[(size_t)b.info.guest].id.c_str() : "-");
            for (auto& n : b.notes) fprintf(ev, "note\t%d\t%.3f\t%.3f\t%.0f\t%.2f\t%s\t%d\n", n.ch / 2, n.beat, n.dur, n.key, n.vel, b.info.patch[n.ch / 2] >= 0 ? patches()[(size_t)b.info.patch[n.ch / 2]].id : "?", n.guest);
        }
        if (verbose && (b.info.piece != lastPiece || b.info.section != lastSec)) {
            if (b.info.piece != lastPiece) {
                fprintf(stderr, "== %.1fs  %s  %s %s  %.0f BPM  %d/4  %d bars |", (double)at / sr, b.info.title.c_str(), noteName(b.info.key), modeName((Mode)b.info.mode), b.bpm, b.info.metre, b.info.pieceBars);
                for (auto& s : b.sets) if (s.ch / 2 == CKick) fprintf(stderr, " kit=%s", s.bank.c_str());
                static const char* R[] = {"kick", "snare", "hats", "perc", "bass", "comp", "comp2", "pad", "arp", "lead", "stab", "tex", "harm", "form"};
                for (int k = 0; k < RoleCount; k++) if (b.info.source[k] >= 0) fprintf(stderr, " %s=%s", R[k], styles()[(size_t)b.info.source[k]].id.c_str());
                fprintf(stderr, "\n");
            }
            fprintf(stderr, "   %6.1fs %c %2d bars e%.2f  %-10s", (double)at / sr, b.info.section, b.info.bars, b.info.energy, b.info.chord.c_str());
            for (int k = 0; k < ChanCount; k++) if (b.info.patch[k] >= 0) fprintf(stderr, " %s", patches()[(size_t)b.info.patch[k]].id);
            fprintf(stderr, "\n");
            lastPiece = b.info.piece; lastSec = b.info.section;
        }
    };
    double sec = a.count("sec") ? std::stod(a["sec"]) : 60;
    std::vector<float> x((size_t)(sec * sr) * 2);
    auto t0 = std::chrono::steady_clock::now();
    size_t next = 0, level = 0;
    int peakVoices = 0;
    if (a.count("song")) {                                             // one song by its own number. --seed begins a listening
        e.set(plan[next++].second);
        e.replay(std::stoull(a["song"]), -1, FirstPiece);
    }
    for (size_t f = 0; f < x.size() / 2; f += 512) {
        while (next < plan.size() && plan[next].first * sr <= (double)f) e.set(plan[next++].second);
        while (level < mixes.size() && mixes[level].time * sr <= (double)f) {
            const auto& m = mixes[level++];
            e.setLevels(m.drums, m.bass, m.backing, m.lead);
        }
        e.render(&x[f * 2], (int)std::min<size_t>(512, x.size() / 2 - f));
        peakVoices = std::max(peakVoices, e.voicesPlaying());
    }
    double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (ev) fclose(ev);
    if (a.count("out")) writeWav(a["out"], x, sr);
    fprintf(stderr, "%.0f s of music in %.2f s (%.0fx), up to %d voices, %.0f MB of instruments, loudness %.1f\n", sec, el, sec / el, peakVoices, (double)e.store.bytes() / 1e6, e.loudness());
}
