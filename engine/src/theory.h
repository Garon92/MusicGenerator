// Scales, chords, Roman numerals and voice leading.
#pragma once
#include "common.h"

namespace mg {

enum Mode : int { Ionian, Dorian, Phrygian, Lydian, Mixolydian, Aeolian, HarmonicMinor, MelodicMinor, PhrygianDominant, MajorPenta, MinorPenta, Blues, ModeCount };

// Pitch classes of a mode relative to its tonic. Pentatonic and blues scales keep their parent for harmony.
const std::vector<int>& modeSteps(Mode m);
Mode parentMode(Mode m);
bool isMinor(Mode m);
const char* modeName(Mode m);
int modeFromName(std::string_view s);

struct Chord {
    int root = 0;          // pitch class, absolute (0 = C) once placed in a key
    int bass = 0;          // pitch class of the lowest note
    int third = 4;         // 3, 4, 2 (sus2), 5 (sus4), -1 (power chord)
    int fifth = 7;         // 6, 7, 8
    int seventh = -1;      // 9 (sixth or dim7), 10, 11
    int ninth = -1;        // 13, 14, 15
    int eleventh = -1;     // 17, 18
    int thirteenth = -1;   // 20, 21
    bool minor() const { return third == 3; }
    bool dominant() const { return third == 4 && seventh == 10; }
    bool operator==(const Chord& o) const { return std::memcmp(this, &o, sizeof(Chord)) == 0; }
    uint16_t mask() const;                 // pitch classes that sound
    bool has(int pc) const { return mask() >> mod(pc, 12) & 1; }
    std::string name(bool sharps = false) const;
};

// "bVImaj7", "ii7", "V7alt", "i/b7" ... relative to tonic 0; add the key with transpose().
Chord parseRoman(std::string_view token);
Chord transpose(Chord c, int key);
// Adds sevenths, ninths and thirteenths that fit the chord's function. amount 0..1.
void enrich(Chord& c, float amount, Rng& rng, uint16_t keyMask);
uint16_t scaleMask(int key, Mode m);
// The key's scale bent so that every chord tone belongs to it.
uint16_t chordScale(uint16_t key, const Chord& c);
int nearestInMask(int note, uint16_t mask, int dir = 0);
int stepInMask(int note, uint16_t mask, int steps);

enum class Voicing : int { Triad, Open, Rootless, Power, Quartal, Shell, Wide, Guitar, Octaves };
// Notes low to high; close to the previous voicing so that voices move as little as possible.
std::vector<int> voiceChord(const Chord& c, Voicing type, int size, int lo, int hi, const std::vector<int>& prev);

const char* noteName(int pc, bool sharps = false);
bool sharpKey(int tonic, Mode m);

}  // namespace mg
