// who.cpp STYLES SEEDS… — who performs in a piece and when: every bar with words shows its block (a, b, c… verses, H hook; ' = the guest's words over the leader's band)
#include <cstdio>
#include "compose.h"
#include "singers.h"
using namespace mg;
int main(int argc, char** argv) {
    Settings s; std::string l = argv[1]; for (size_t i = 0; i < l.size();) { size_t e = std::min(l.find(',', i), l.size()), c = l.find(':', i); if (c > e) c = e; s.styles.push_back({styleIndex(l.substr(i, c - i)), c < e ? (float)atof(l.substr(c + 1, e - c - 1).c_str()) : 1.f}); i = e + 1; }
    const int a = atoi(argv[2]), b = argc > 3 ? atoi(argv[3]) : a;
    for (int seed = a; seed <= b; ++seed) { Composer c((uint64_t)seed); c.set(s); std::string f; double sec = 0; std::string who; float bpm = 0; int words = 0, bars = 0; bool voiced = false;
        for (;;) { BarOut o = c.next(); voiced |= o.info.voiced; if (o.info.bar == 0) { f += ' '; f += o.info.section; f += ':'; } char u = 0; bool guest = false; for (auto& n : o.notes) if (n.ch / 2 == CVoice && n.beat < 1.5f) { const Singer& x = singers()[(size_t)n.singer]; if (who.find(x.id) == std::string::npos) who += std::string(who.empty() ? "" : "+") + x.id; auto* k = x.block((int)n.key); u = k && k->use == 'h' ? 'H' : (char)('a' + (int)n.key); guest = n.guest; } f += u ? u : o.info.way == 'g' ? '-' : o.info.way == 't' ? '=' : '.'; if (u && guest && o.info.way != 'g') f += '\''; words += u != 0; ++bars; sec += o.beats * 60 / o.bpm; bpm = (float)o.bpm; if (o.info.pieceBar + 1 >= o.info.pieceBars) { printf("seed %d %s%s%s %.0f bpm %.0f s words %d/%d %s%s\n", seed, o.info.leader >= 0 ? styles()[(size_t)o.info.leader].id.c_str() : "", o.info.guest >= 0 ? "+" : "", o.info.guest >= 0 ? styles()[(size_t)o.info.guest].id.c_str() : "", bpm, sec, words, bars, who.empty() ? "nobody" : who.c_str(), voiced ? "" : " (not voiced)"); break; } }
        printf("   %s\n", f.c_str()); }
}
