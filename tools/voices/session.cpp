// session.cpp STYLES PIECES ROOTS… — what one hears in one listening: who performs, which verses, and how soon a verse comes back
#include <cstdio>
#include <map>
#include <set>
#include "compose.h"
#include "singers.h"
using namespace mg;
int main(int argc, char** argv) {
    Settings s; std::string l = argv[1]; for (size_t i = 0; i < l.size();) { size_t e = std::min(l.find(',', i), l.size()), c = l.find(':', i); if (c > e) c = e; s.styles.push_back({styleIndex(l.substr(i, c - i)), c < e ? (float)atof(l.c_str() + c + 1) : 1.f}); i = e + 1; }
    const int pieces = atoi(argv[2]); std::map<int, int> back; int heard = 0, same = 0; double verses = 0; bool talk = argc == 4;
    for (int a = 3; a < argc; ++a) { Composer c((uint64_t)atoi(argv[a])); c.set(s); std::map<std::pair<int, int>, int> last; std::string f; std::set<int> now; std::set<int> who; int before = -1; double sec = 0;
        for (int piece = 0; piece < pieces;) { BarOut o = c.next(); sec += o.beats * 60 / o.bpm;
            for (auto& n : o.notes) if (n.ch / 2 == CVoice) { const Singer& m = singers()[(size_t)n.singer]; const Block& b = m.blocks[(size_t)(int)n.key]; who.insert(n.singer); if (b.use == 'h') continue;
                if (now.insert(n.singer * 100 + (int)n.key).second) { ++heard; auto& p = last[{n.singer, (int)n.key}]; if (p) back[piece + 1 - p]++; p = piece + 1; f += (char)('a' + (int)n.key); } }
            if (o.info.pieceBar + 1 == o.info.pieceBars) { std::string names; for (int w : who) names += std::string(singers()[(size_t)w].id) + " "; verses += (double)now.size(); if (talk) printf("%2d %-16s %4.0f s  %s\n", piece + 1, names.c_str(), sec, f.c_str());
                if (!who.empty() && *who.begin() == before) ++same; before = who.empty() ? -1 : *who.begin(); f.clear(), now.clear(), who.clear(), sec = 0, ++piece; } } }
    printf("%s: %.1f verses in a piece, the same performer again %.0f %%, a verse comes back after", l.c_str(), verses / pieces / (argc - 3), 100. * same / (pieces - 1) / (argc - 3)); for (auto& [d, n] : back) if (d < 9) printf("  %d: %.0f %%", d, 100. * n / heard); puts("");
}
