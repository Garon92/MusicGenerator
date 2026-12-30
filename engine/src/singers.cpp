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
// How loud a voice is against the band was measured on recordings of every genre. A little more than there, because these
// words are heard through the speaker of a phone.
float voiceLevel(std::string_view genre) {
    struct Level { std::string_view genre; float db; };
    static constexpr Level levels[] = {
#include "microphones.inc"
    };
    for (auto& l : levels) if (l.genre == genre) return l.db;
    return 0;
}
Syllable syllableAt(const Block& block, int sixteenth) {
    const std::string_view words = block.words;
    if (sixteenth < 0 || sixteenth >= (int)words.size() || words[(size_t)sixteenth] == '.') return {};
    int at = sixteenth;
    while (at > 0 && words[(size_t)at] == '-') --at;
    const char c = words[(size_t)at];
    return {c >= 'a' && c <= 'i' ? (float)(c - 'a' + 1) / 9.f : .4f, at == sixteenth};
}

std::vector<Sung> tuneOf(const Block& block, int bar, int key) {
    std::vector<Sung> out;
    const std::string_view signs = block.tune;
    const int root = 60 + mod(key + 5, 12) - 5 - 24;           // the middle key note is between G and F sharp
    for (int k = bar * 16; k < bar * 16 + 16 && k < (int)signs.size(); ++k) {
        const char c = signs[(size_t)k];
        if (c == '.' || c == '-') continue;
        int end = k + 1;
        while (end < (int)signs.size() && signs[(size_t)end] == '-') ++end;
        out.push_back({(float)(k - bar * 16) / 4, (float)(end - k) / 4, root + (c <= 'Z' ? c - 'A' : c - 'a' + 26), syllableAt(block, k).strength});
    }
    return out;
}
std::vector<std::pair<float, Chord>> chordsUnder(const Block& block, int bar, int key) {
    std::vector<std::pair<float, Chord>> out;
    const std::string_view signs = block.chords;
    for (size_t half = 0; half < 2; ++half) {
        const size_t at = ((size_t)bar * 2 + half) * 2;
        if (at + 1 >= signs.size()) break;
        Chord c;
        c.root = c.bass = mod(key + (signs[at] <= '9' ? signs[at] - '0' : signs[at] - 'a' + 10), 12);
        switch (signs[at + 1]) {
            case 'm': c.third = 3; break;
            case 'n': c.third = 3, c.seventh = 10; break;
            case '7': c.seventh = 10; break;
            case 'j': c.seventh = 11; break;
            case 'd': c.third = 3, c.fifth = 6; break;
            case 's': c.third = 5; break;
            default: break;
        }
        if (out.empty() || !(out.back().second == c)) out.push_back({(float)half * 2, c});
    }
    return out;
}

}  // namespace mg
