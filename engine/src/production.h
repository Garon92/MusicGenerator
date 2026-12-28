#pragma once
#include "compose.h"

namespace mg::production {
// These changes apply to the cached genre book, not to the assets on disk.
inline void palette(Style& style, Role part, std::initializer_list<std::pair<const char*, float>> items) {
    auto& patches = style.part[part].patches;
    patches.clear();
    for (auto [id, weight] : items) patches.push_back({patchIndex(id), weight});
}
inline void progression(Style& style, Mode mode, std::initializer_list<const char*> bars, char section = 0) {
    Progression p{mode, section, {}};
    for (auto chord : bars) p.bars.push_back({parseRoman(chord)});
    style.progs.push_back(std::move(p));
}
inline int registerAt(int pc, int low) { return low + mod(pc - low, 12); }
} // namespace mg::production
