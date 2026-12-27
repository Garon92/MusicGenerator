// Reconstruct form and timing from audible bars, separately for both composers.
// 5 independent runs of 17 songs give 80 adjacent pairs per setting.
#include "compose.h"
#include <cstdio>
#include <stdexcept>

namespace {
struct Song {
    std::string form, order;
    int chorus = -1, drop = -1;
    double seconds = 0;
    int broken = 0;
};

Song hear(mg::Composer& c, int version) {
    Song s;
    int bars = 1;
    for (int k = 0; k < bars; ++k) {
        auto bar = c.next();
        auto& i = bar.info;
        if (i.pieceBar != k || i.generation != version) throw std::runtime_error("Wrong song or version");
        if (!k) bars = i.pieceBars;
        if (!i.bar) {
            char prev = s.order.empty() ? '-' : s.order.back();
            if ((prev == 'u' && i.section != 'd') || (prev == 'p' && i.section != 'b' && i.section != 'u')) s.broken++;
            s.form += i.section + std::to_string(i.bars);
            s.order += i.section;
            if (i.section == 'b' && s.chorus < 0) s.chorus = k;
            if (i.section == 'd' && s.drop < 0) s.drop = k;
        }
        s.seconds += 60.0 * bar.beats / bar.bpm;
    }
    return s;
}

struct Stats {
    int songs = 0, pairs = 0, forms = 0, orders = 0, peaks = 0, aligned = 0, broken = 0;
    double seconds = 0;
    void add(const Song& prev, const Song& now) {
        ++songs;
        broken += now.broken;
        seconds += now.seconds;
        if (prev.form.empty()) return;
        ++pairs;
        forms += prev.form == now.form;
        orders += prev.order == now.order;
        // A drop takes precedence over a chorus in dance music. A jazz head
        // is the theme itself and is also counted when marked 'b'.
        bool drop = prev.drop >= 0 && now.drop >= 0;
        if (drop || (prev.drop < 0 && now.drop < 0 && prev.chorus >= 0 && now.chorus >= 0)) {
            ++peaks;
            aligned += drop ? prev.drop == now.drop : prev.chorus == now.chorus;
        }
    }
    void print(const char* label, int generation) const {
        std::printf("%s,%d,%d,%d,%d,%d,%d,%d,%d,%.2f\n", label, generation, songs, pairs,
                    forms, orders, peaks, aligned, broken, seconds / songs);
    }
};
}

int main() {
    std::puts("style,generation,songs,pairs,same_form,same_order,peak_pairs,same_peak_bar,broken_links,mean_seconds");
    for (int gen : {mg::DrumGeneration, mg::FormGeneration}) {
        Stats all;
        for (int style = -1; style < (int)mg::styles().size(); ++style) {
            mg::Settings settings;
            if (style < 0) settings.styles = {{mg::styleIndex("synthwave"), 0.6f}, {mg::styleIndex("deephouse"), 0.4f}};
            else settings.styles = {{style, 1}};
            Stats stats;
            for (int seed = 1701; seed <= 1705; ++seed) {
                mg::Composer c(seed);
                c.set(settings);
                Song prev;
                for (int song = 0; song < 17; ++song) {
                    // Give both versions their own target tempo, excluding
                    // the brief glide from the preceding song.
                    c.replay(c.seedOf(song), -1, song ? mg::FullIntro : mg::FirstPiece, 0, gen);
                    auto now = hear(c, gen);
                    stats.add(prev, now);
                    if (style >= 0) all.add(prev, now);
                    prev = std::move(now);
                }
            }
            stats.print(style < 0 ? "DEFAULT" : mg::styles()[style].id.c_str(), gen);
        }
        all.print("ALL", gen);
    }
}
