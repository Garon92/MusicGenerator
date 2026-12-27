// Compare the beat of successive songs at the same settings. The old composer
// replays exactly the same seeds, starting keys, tempos and intro lengths.
#include "compose.h"
#include <array>
#include <cstdio>
#include <set>
#include <stdexcept>

namespace {
using Onsets = std::set<std::pair<int, int>>; // channel and time, excluding humanisation in ms
struct Block {
    char section = 0;
    int start = -1, metre = 0;
    Onsets kit, feetAndSnare, percussion;

    void read(const mg::BarOut& bar, const char* sections) {
        const auto& i = bar.info;
        if (start < 0 && !i.bar && i.bars >= 8 && std::strchr(sections, i.section)) {
            section = i.section;
            start = i.pieceBar;
            metre = i.metre;
        }
        if (start < 0 || i.pieceBar - start >= 8) return;
        for (auto& n : bar.notes) {
            int channel = n.ch / 2;
            int tick = i.bar * 1000 + (int)std::lround(96 * n.beat);
            if (channel <= mg::CHats) kit.emplace(channel, tick);
            if (channel <= mg::CSnare) feetAndSnare.emplace(channel, tick);
            if (channel == mg::CPerc) percussion.emplace((int)n.key, tick);
        }
    }
};

struct Take {
    Block first, chorus;
    void read(const mg::BarOut& bar) {
        first.read(bar, "absd");
        chorus.read(bar, "bd");
    }
};

struct Pair { Take old, current; };
struct Stats {
    int pairs = 0, oldNear = 0, newNear = 0;
    static bool near(const Onsets& a, const Onsets& b) {
        size_t matches = 0;
        for (auto& onset : a) matches += b.count(onset);
        return 20 * matches >= 9 * (a.size() + b.size());
    }
    void compare(const Pair& prev, const Pair& now, Block Take::* part, Onsets Block::* drums) {
        auto& a = prev.old.*part;
        auto& b = now.old.*part;
        auto& x = prev.current.*part;
        auto& y = now.current.*part;
        if (!a.section || a.section != b.section || a.metre != b.metre) return;
        for (auto p : {&a, &b, &x, &y}) if ((p->*drums).size() < 6) return;
        ++pairs;
        oldNear += near(a.*drums, b.*drums);
        newNear += near(x.*drums, y.*drums);
    }
    void print(const char* label, const char* part) const {
        if (pairs) std::printf("%s,%s,%d,%d,%d,%.2f,%.2f\n", label, part, pairs, oldNear, newNear,
                               100.0 * oldNear / pairs, 100.0 * newNear / pairs);
    }
};

struct Report {
    Stats kit, core, chorus, perc;
    void add(const Pair& prev, const Pair& now) {
        kit.compare(prev, now, &Take::first, &Block::kit);
        core.compare(prev, now, &Take::first, &Block::feetAndSnare);
        chorus.compare(prev, now, &Take::chorus, &Block::kit);
        perc.compare(prev, now, &Take::first, &Block::percussion);
    }
    void print(const char* label) const {
        kit.print(label, "first");
        core.print(label, "kick_snare");
        chorus.print(label, "chorus_drop");
        perc.print(label, "perc");
    }
};

Pair hear(mg::Composer& current, mg::Composer& old) {
    Pair song;
    // Keep this a 1.5 vs 1.6 comparison even after the default composer
    // starts arranging songs differently. Recreate natural intro lengths.
    int number = current.pieceIndex() + 1;
    current.replay(current.seedOf(number), -1, number ? mg::FullIntro : mg::FirstPiece, 0, mg::DrumGeneration);
    int bars = 1;
    for (int k = 0; k < bars; ++k) {
        auto bar = current.next();
        const auto& i = bar.info;
        if (!k) {
            bars = i.pieceBars;
            old.replay(i.seed, i.home, i.startMode, i.startBpm, mg::PhraseGeneration);
        }
        auto before = old.next();
        const auto& j = before.info;
        if (i.generation != mg::DrumGeneration || j.generation != mg::PhraseGeneration ||
            i.metre != j.metre || i.seed != j.seed || i.bar != j.bar || i.section != j.section ||
            i.bars != j.bars || i.pieceBars != j.pieceBars) throw std::runtime_error("Mismatched scores");
        song.current.read(bar);
        song.old.read(before);
    }
    return song;
}
} // namespace

int main() {
    Report all;
    std::puts("styles,part,pairs,near15,near16,near15_pct,near16_pct");
    for (int style = -1; style < (int)mg::styles().size(); ++style) {
        mg::Settings settings;
        if (style < 0) settings.styles = {{mg::styleIndex("synthwave"), 0.6f}, {mg::styleIndex("deephouse"), 0.4f}};
        else settings.styles = {{style, 1}};
        Report report;
        for (int seed = 1701; seed <= 1705; ++seed) {
            mg::Composer current(seed), old(seed);
            current.set(settings); old.set(settings);
            Pair prev = hear(current, old);
            for (int song = 1; song < 17; ++song) {
                Pair now = hear(current, old);
                report.add(prev, now);
                if (style >= 0) all.add(prev, now);
                prev = std::move(now);
            }
        }
        report.print(style < 0 ? "DEFAULT" : mg::styles()[style].id.c_str());
    }
    all.print("ALL");
    return all.kit.pairs ? 0 : 1;
}
