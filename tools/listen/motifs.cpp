// Compare eight-bar returns of the lead in both composers, before synthesis.
#include "compose.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
constexpr int ticksPerBeat = 96;
constexpr int blockBars = 8;
using Onsets = std::vector<std::pair<int, int>>; // tick in block, absolute pitch
using Section = std::vector<Onsets>;

bool eligible(const Onsets& notes, int barTicks) {
    if (notes.size() < blockBars) return false;
    int lastBar = -1, active = 0;
    for (const auto& note : notes) {
        int bar = note.first / barTicks;
        if (bar != lastBar) ++active;
        lastBar = bar;
    }
    return active >= blockBars / 2;
}

// Sørensen–Dice coefficient. Each matching onset counts once in each block.
double similarity(const Onsets& a, const Onsets& b) {
    auto i = a.begin(), j = b.begin();
    int matches = 0;
    while (i != a.end() && j != b.end()) {
        if (*i < *j) ++i;
        else if (*j < *i) ++j;
        else { ++matches; ++i; ++j; }
    }
    return 2.0 * matches / (a.size() + b.size());
}

Onsets head(const Onsets& notes, int barTicks) {
    auto end = std::find_if(notes.begin(), notes.end(), [=](auto n) { return n.first >= 2 * barTicks; });
    return {notes.begin(), end};
}

struct Stats {
    int pairs = 0, near = 0, heads = 0;
    double headSum = 0;

    void compare(const Onsets& a, const Onsets& b, int barTicks) {
        if (!eligible(a, barTicks) || !eligible(b, barTicks)) return;
        ++pairs;
        if (similarity(a, b) >= 0.90) ++near;
        auto x = head(a, barTicks), y = head(b, barTicks);
        if (x.empty() || y.empty()) return;
        ++heads;
        headSum += similarity(x, y);
    }
};

void measure(const mg::Settings& settings, int seed, int generation, Stats& stats) {
    mg::Composer composer(seed);
    composer.set(settings);
    composer.replay(composer.seedOf(0), -1, mg::FirstPiece, 0, generation);
    std::map<char, Section> previous;
    Section current;
    int bars = 1;
    for (int i = 0; i < bars; ++i) {
        auto bar = composer.next();
        const auto& info = bar.info;
        if (info.generation != generation) throw std::runtime_error("Requested composer unavailable");
        bars = info.pieceBars;
        char type = info.section;
        if (type == 'i' || type == 'o' || type == 'e') continue;
        if (info.bar == 0) current = Section(info.bars / blockBars);
        int barTicks = (int)std::lround(bar.beats * ticksPerBeat);
        int blockTicks = blockBars * barTicks;
        for (const auto& n : bar.notes) {
            if (n.ch / 2 != mg::CLead) continue;
            int tick = info.bar * barTicks + (int)std::lround(n.beat * ticksPerBeat);
            if (tick < 0 || tick / blockTicks >= (int)current.size()) continue;
            current[tick / blockTicks].emplace_back(tick % blockTicks, (int)std::lround(n.key));
        }
        if (info.bar + 1 != info.bars) continue;
        // Only compare equal offsets in consecutive occurrences of the same section.
        auto& prior = previous[type];
        for (size_t j = 0; j < current.size(); ++j) {
            std::sort(current[j].begin(), current[j].end());
            if (j < prior.size()) stats.compare(current[j], prior[j], barTicks);
        }
        prior = std::move(current);
    }
}
}  // namespace

int main() {
    std::puts("generation,pairs,near90_pct,head_n,head_mean_pct");
    for (int generation : {mg::ClassicGeneration, mg::PhraseGeneration}) {
        Stats stats;
        for (int style = 0; style < (int)mg::styles().size(); ++style) {
            mg::Settings settings;
            settings.styles = {{style, 1}};
            for (int seed = 1701; seed <= 1724; ++seed) measure(settings, seed, generation, stats);
        }
        if (!stats.pairs || !stats.heads) return 1;
        std::printf("%s,%d,%.2f,%d,%.2f\n", generation == mg::ClassicGeneration ? "classic" : "phrase",
                    stats.pairs, 100.0 * stats.near / stats.pairs, stats.heads, 100.0 * stats.headSum / stats.heads);
    }
}
