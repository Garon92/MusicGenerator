// People who rap and sing. Their performances were made ahead and cut into blocks of a few bars (tools/voices). The
// composer decides who performs and which block comes when, the player keeps the words on the beat of the band.
#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include "theory.h"

namespace mg {

struct Block {
    uint32_t start;                                            // frame of its first downbeat in the bank
    float beat;                                                // how many frames a beat takes there
    float in, mid, out;                                        // beats from there to the first word, below 0 a pickup, to the breath in the middle (0: none) and to the end of the last word
    uint8_t bars;
    char use;                                                  // v a verse, h a hook, - words that only saved songs know
    const char* words;                                         // one sign for every sixteenth: . nobody, a–i a syllable, the later the louder, - it goes on
    const char* chords = "";                                   // sung: two signs for every half bar, semitones above the key note (0–b) and M major, m minor, 7, n minor 7, j major 7, d diminished, s suspended
    const char* tune = "";                                     // sung: one sign for every sixteenth: . nobody, - it goes on, A–Z and a–z semitones from two octaves below the middle key note
};
struct Singer {
    const char *id, *bank, *genres;                            // genres: names with a space between them, his own first. A - leaves a place empty
    float bpm;                                                 // as the genre counts it
    int key;                                                   // of a tune, -1 for somebody who speaks and fits any key
    bool minor;
    float level;                                               // dB against everybody else who performs
    int since, until;                                          // generations of the composer. Whoever has been published stays as he is: a saved song keeps its words
    std::vector<Block> blocks;

    bool knows(std::string_view genre) const;
    bool performs(std::string_view genre, int generation) const { return generation >= since && generation <= until && knows(genre); }
    bool sings() const { return key >= 0; }
    const Block* block(int index) const { return index >= 0 && index < (int)blocks.size() ? &blocks[(size_t)index] : nullptr; }
};
const std::vector<Singer>& singers();
float voiceLevel(std::string_view genre);                      // dB, how far in front of the band a voice stands there
float brightness(std::string_view bank);                       // dB above four kilohertz against everybody else
int singerOf(std::string_view bank);                           // -1 when it is an instrument
// How loud the words are in a sixteenth of a block, 0–1, and whether a syllable begins there.
struct Syllable { float strength = 0; bool begins = false; };
Syllable syllableAt(const Block& block, int sixteenth);
struct Sung { float beat, dur; int pitch; float strength; };
std::vector<Sung> tuneOf(const Block& block, int bar, int key);     // the notes of a bar, for the same key
uint16_t sungOver(const Block& block, float from, float to, int key);     // the tones held between two beats of a block, bit 0 = C
int harmonyAt(const Block& block, int sixteenth, bool minor, bool above);  // how far from the tune somebody sings along, in semitones
// Who sings along where: the voices above (1) and below (2) the tune, how loud, and whether they do so in the verses, too.
struct Choir { int parts = 0; float level = 0; bool always = false; };
Choir choirOf(std::string_view genre);
std::vector<std::pair<float, Chord>> chordsUnder(const Block& block, int bar, int key);     // of a bar of a sung block, for a tune in this key
std::vector<std::pair<float, Chord>> chordsUnder(const Block& block, float from, float stride, int key);     // of a bar of a band that counts its beat in halves or doubles

}  // namespace mg
