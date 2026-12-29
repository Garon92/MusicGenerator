#include "singers.h"

namespace mg {

const std::vector<Singer>& singers() {
    static const std::vector<Singer> all = {
#include "singers.inc"
    };
    return all;
}
bool Singer::knows(std::string_view genre) const {
    for (std::string_view list = genres; !list.empty();) {
        const size_t end = list.find(' ');
        if (list.substr(0, end) == genre) return true;
        if (end == std::string_view::npos) break;
        list.remove_prefix(end + 1);
    }
    return false;
}
int singerOf(std::string_view bank) {
    if (!bank.starts_with("vox_")) return -1;
    const auto& all = singers();
    for (size_t i = 0; i < all.size(); ++i) if (bank == all[i].bank) return (int)i;
    return -1;
}
Syllable syllableAt(const Block& block, int sixteenth) {
    const std::string_view words = block.words;
    if (sixteenth < 0 || sixteenth >= (int)words.size() || words[(size_t)sixteenth] == '.') return {};
    int at = sixteenth;
    while (at > 0 && words[(size_t)at] == '-') --at;
    const char c = words[(size_t)at];
    return {c >= 'a' && c <= 'i' ? (float)(c - 'a' + 1) / 9.f : .4f, at == sixteenth};
}

}  // namespace mg
