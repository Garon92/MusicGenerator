// How hard the drums of every genre are hit in songs of its own, for hits.inc. No sound is needed, the notes are enough.
//   c++ -std=c++20 -O2 -I engine/src tools/balance/hits.cpp LIBENGINE -o hits && ./hits $(tail -n +2 tools/fidelity/traits.tsv | cut -f1) > engine/src/hits.inc
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "compose.h"
#include "duet.h"
using namespace mg;

int main(int argc, char** argv) {
    puts("// How hard the drums of every genre are hit in songs of its own, 10 log10 of poundOf in a second (tools/balance/hits.cpp).");
    for (int i = 1; i < argc; ++i) {
        std::vector<double> bars;
        for (uint64_t seed = 1; seed <= 12; ++seed) {
            Composer c(seed * 7919);
            Settings s;
            s.styles = {{styleIndex(argv[i]), 1.f}};
            c.set(s);
            for (BarOut b = c.next();; b = c.next()) {
                double hard = 0;
                for (auto& x : b.notes) if (x.ch / 2 <= CCym) hard += company::poundOf(x.ch / 2, x.vel);
                if (hard > 0) bars.push_back(hard * b.bpm / 60 / b.beats);
                if (b.info.pieceBar + 1 >= b.info.pieceBars) break;
            }
        }
        if (bars.empty()) continue;
        // As loudness is measured: bars far below the others do not count.
        double mean = 0, sum = 0;
        for (double x : bars) mean += x / (double)bars.size();
        int count = 0;
        for (double x : bars) if (x > .1 * mean) sum += x, ++count;
        printf("{\"%s\", %.1ff},\n", argv[i], 10 * std::log10(sum / count));
    }
}
