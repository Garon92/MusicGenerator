// People who rap and sing. Their performances were made ahead and cut into blocks of a few bars (tools/voices). The
// composer decides who performs and which block comes when, the player keeps the words on the beat of the band.
#pragma once
#include <cstdint>
#include <string_view>
#include <vector>

namespace mg {

struct Block {
    uint32_t start;                                            // frame of its first downbeat in the bank
    float beat;                                                // how many frames a beat takes there
    float in, out;                                             // beats from there to the first word, below 0 a pickup, and to the end of the last one
    uint8_t bars;
    char use;                                                  // v a verse, h a hook
    const char* words;                                         // one sign for every sixteenth: . nobody, a–i a syllable, the later the louder, - it goes on
};
struct Singer {
    const char *id, *bank, *genres;                            // genres: names with a space between them
    float bpm;                                                 // as the genre counts it
    int key;                                                   // of a tune, -1 for somebody who speaks and fits any key
    bool minor;
    float level;                                               // dB against everybody else who performs
    std::vector<Block> blocks;

    bool knows(std::string_view genre) const;
    const Block* block(int index) const { return index >= 0 && index < (int)blocks.size() ? &blocks[(size_t)index] : nullptr; }
};
const std::vector<Singer>& singers();
int singerOf(std::string_view bank);                           // -1 when it is an instrument
// How loud the words are in a sixteenth of a block, 0–1, and whether a syllable begins there.
struct Syllable { float strength = 0; bool begins = false; };
Syllable syllableAt(const Block& block, int sixteenth);

}  // namespace mg
