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
// Everybody was recorded a little brighter or darker. The strip of the voice takes that away, so that a genre sounds the
// same whoever sings.
float brightness(std::string_view bank) {
    struct Tone { std::string_view bank; float db; };
    static constexpr Tone tones[] = {
#include "singers_tone.inc"
    };
    for (auto& t : tones) if (t.bank == bank) return t.db;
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
uint16_t sungOver(const Block& block, float from, float to, int key) {
    const std::string_view signs = block.tune;
    uint16_t held = 0;
    for (size_t k = (size_t)std::max(0L, std::lround(from * 4)); k < signs.size() && (long)k < std::lround(to * 4); ++k) {
        size_t begin = k, end = k + 1;
        while (begin > 0 && signs[begin] == '-') --begin;
        while (end < signs.size() && signs[end] == '-') ++end;
        const char c = signs[begin];
        if (c == '.' || c == '-' || end - begin < 2) continue;       // a sixteenth only passes by
        held |= (uint16_t)(1u << mod(key + (c <= 'Z' ? c - 'A' : c - 'a' + 26), 12));
    }
    return held;
}
static Chord chordOf(char root, char kind, int key) {
    Chord c;
    c.root = c.bass = mod(key + (root <= '9' ? root - '0' : root - 'a' + 10), 12);
    switch (kind) {
        case 'm': c.third = 3; break;
        case 'n': c.third = 3, c.seventh = 10; break;
        case '7': c.seventh = 10; break;
        case 'j': c.seventh = 11; break;
        case 'd': c.third = 3, c.fifth = 6; break;
        case 's': c.third = 5; break;
        default: break;
    }
    return c;
}

// A second voice takes the nearest tone of the chord that is a third or more away. While the tune only passes by, it goes
// along the scale, a third away.
int harmonyAt(const Block& block, int sixteenth, bool minor, bool above) {
    const std::string_view tune = block.tune, chords = block.chords;
    const int size = (int)tune.size();
    if (!size) return 0;
    auto tone = [&](int k) { return tune[(size_t)k] != '.' && tune[(size_t)k] != '-'; };
    int k = std::clamp(sixteenth, 0, size - 1), end = k;
    while (k > 0 && tune[(size_t)k] == '-') --k;
    if (!tone(k)) {                                            // in a pause everybody gets ready for the next tone
        while (k < size && !tone(k)) ++k;
        if (k == size) for (k = size - 1; k > 0 && !tone(k);) --k;
        if (!tone(k)) return 0;
    }
    for (end = k + 1; end < size && tune[(size_t)end] == '-';) ++end;
    const char c = tune[(size_t)k];
    const int pitch = c <= 'Z' ? c - 'A' : c - 'a' + 26;
    const uint16_t scale = scaleMask(0, minor ? Aeolian : Ionian);
    const uint16_t chord = (size_t)(k / 8 * 2 + 1) < chords.size() ? chordOf(chords[(size_t)(k / 8 * 2)], chords[(size_t)(k / 8 * 2 + 1)], 0).mask() : 0;
    auto in = [&](uint16_t mask, int d) { return mask >> mod(pitch + (above ? d : -d), 12) & 1; };
    int far = 0;
    if (in(chord, 0) || end - k > 2) for (int d = 3; d <= 7 && !far; ++d) if (in(chord, d)) far = d;
    for (int d = 1, steps = 0; !far && d <= 5; ++d) if (in(scale | chord, d) && ++steps == 2) far = std::max(d, 3);
    return above ? far : -far;
}
Choir choirOf(std::string_view genre) {
    struct Row { std::string_view genres; Choir choir; };
    static constexpr Row rows[] = {
        {" gospel ", {3, .62f, false}},
        {" sertanejo norteno ", {1, .55f, true}},              // two people sing the whole song together
        {" banda corrido ranchera mariachi ", {1, .5f, false}},
        {" country countrypop folk indiefolk folkrock irishfolk celtic acousticpop singersongwriter popballad polka ", {1, .4f, false}},
        {" bluegrass reggae ska soca salsa merengue cumbia samba pagode afrobeats ", {3, .4f, false}},
        {" soul motown disco rb neosoul newjackswing nudisco funk ", {3, .34f, false}},
        {" pop poprock dancepop synthpop electropop indiepop bedroompop kpop jpop citypop mandopop latinpop edm hyperpop ", {3, .3f, false}},
        {" rock hardrock alternativerock latinrock symphonicmetal newwave indie poppunk progressiverock psychedelicrock ", {1, .32f, false}},
    };
    const std::string name = " " + std::string(genre) + " ";
    for (auto& r : rows) if (r.genres.find(name) != std::string_view::npos) return r.choir;
    return {};
}
std::vector<std::pair<float, Chord>> chordsUnder(const Block& block, int bar, int key) { return chordsUnder(block, (float)bar * 4, 1, key); }
std::vector<std::pair<float, Chord>> chordsUnder(const Block& block, float from, float stride, int key) {
    std::vector<std::pair<float, Chord>> out;
    const std::string_view signs = block.chords;                 // two signs for every half of a bar
    for (int half = std::max(0, (int)std::floor(from / 2 + .01f)); (float)half * 2 < from + 4 * stride - .01f; ++half) {
        const size_t at = (size_t)half * 2;
        if (at + 1 >= signs.size()) break;
        const Chord c = chordOf(signs[at], signs[at + 1], key);
        if (out.empty() || !(out.back().second == c)) out.push_back({std::max(0.f, ((float)half * 2 - from) / stride), c});
    }
    return out;
}

}  // namespace mg
