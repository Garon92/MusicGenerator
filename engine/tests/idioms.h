#include "idiom.h"

// Profiles extend the score without changing the saved catalog, the style
// indices in settings, or which guests can play a given part.
static void testIdioms() {
    const auto& original = styles();
    const auto& book = idioms();
    for (auto& e : styleErrors()) CHECK(false, "%s", e.c_str());
    CHECK(book.size() == original.size() && &book != &original, "chybný počet profilů nebo přepsaný původní zpěvník");
    std::set<std::string> rhythms;
    int cells = 0, patterns = 0, chords = 0;
    for (size_t i = 0; i < std::min(book.size(), original.size()); ++i) {
        const auto& s = book[i];
        const auto& old = original[i];
        const char* id = s.id.c_str();
        CHECK(s.id == old.id && s.family == old.family, "%s: změna pořadí nebo rodiny", id);
        auto checkPhrase = [&](const Pattern& p, const char* alphabet) {
            CHECK(p.notes() > 0 && p.bars.size() <= 2, "%s: prázdná nebo příliš dlouhá fráze %s", id, p.raw.c_str());
            for (auto& bar : p.bars) {
                float length = 0;
                for (auto& step : bar.steps) {
                    CHECK(std::strchr(alphabet, step.c) != nullptr && step.pos == length, "%s: chybná nota ve frázi %s", id, p.raw.c_str());
                    length += step.len;
                }
                CHECK(length == bar.beats, "%s: neúplný takt ve frázi %s", id, p.raw.c_str());
            }
        };
        for (int r = 0; r < RoleCount; ++r) {
            CHECK(s.has((Role)r) == old.has((Role)r), "%s: změněná nabídka partu %d", id, r);
            const auto& part = s.part[r];
            for (auto& p : part.patches)
                CHECK(p.patch >= 0 && p.patch < (int)patches().size() && p.w > 0, "%s: nepoužitelný nástroj", id);
            const size_t start = old.part[r].pats.size();
            if ((r == RComp || r == RBass) && old.has((Role)r))
                CHECK(part.pats.size() >= start + 2, "%s: chybí nové fráze pro part %d", id, r);
            for (size_t j = start; j < part.pats.size(); ++j) {
                checkPhrase(part.pats[j], r == RBass ? "RrO53762asg.-" : "XxomBFTr12345678.-");
                ++patterns;
            }
        }
        CHECK(s.cells.size() >= old.cells.size() + 5, "%s: chybí vlastní melodické fráze", id);
        std::string rhythm;
        for (size_t j = old.cells.size(); j < s.cells.size(); ++j) {
            checkPhrase(s.cells[j], "Xx.-");
            rhythm += s.cells[j].raw;
            ++cells;
        }
        CHECK(rhythm.find('X') != std::string::npos && rhythms.insert(rhythm).second, "%s: chybí vlastní akcenty", id);
        CHECK(s.progs.size() >= old.progs.size() + 2, "%s: chybí nové harmonie", id);
        for (size_t j = old.progs.size(); j < s.progs.size(); ++j) {
            auto& bars = s.progs[j].bars;
            CHECK(bars.size() == 4 || bars.size() == 8 || bars.size() == 12, "%s: délka harmonické fráze", id);
            for (auto& bar : bars) CHECK(bar.size() == 1 || bar.size() == 2, "%s: počet akordů v taktu", id);
            for (size_t prev = 0; prev < j; ++prev)
                CHECK(s.progs[j].mode != s.progs[prev].mode || bars != s.progs[prev].bars, "%s: opakovaný akordový postup %zu", id, j);
            ++chords;
        }
    }
    printf("  %zu stylů, %d nových melodických frází, %d doprovodů a %d akordových postupů\n", book.size(), cells, patterns, chords);
}
