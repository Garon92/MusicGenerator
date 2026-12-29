// Every sound the app can play: recorded instruments and synthesisers with their channel settings.
#pragma once
#include "theory.h"

namespace mg {

enum class Kind : uint8_t { Sample, Analog, Fm, Pluck, Organ, Choir, Riser, Impact, Vinyl, Air, Chop, Words };
enum class BassCircuit : uint8_t { None, Roll, Acid, Neuro, Reese };

struct Patch {
    const char* id;
    const char* fam;              // piano keys organ guitar bass strings brass sax wind mallet folk synth voice drums perc fx
    Kind kind = Kind::Sample;
    const char* bank = nullptr;   // recorded instrument, or a kit
    float acoustic = 1;           // 1 recorded or played by hand, 0 electronic
    int lo = 48, hi = 84;         // where it sounds best
    float trim = 0;               // dB, measured by tools/calibrate
    float a = 0.002f, d = 0.3f, s = 1, r = 0.12f, dyn = 20;
    float cut = 0, cutVel = 0, cutEnv = 0, fd = 0.25f, fs = 0, res = 0.1f, track = 0.4f;
    float vib = 0, vibHz = 5.3f, vibDelay = 0.3f;
    int wave = 0, wave2 = -1;     // 0 saw, 1 square, 2 triangle, 3 sine
    float det2 = 0.08f, mix2 = 0.7f;
    int uni = 1;
    float spread = 0.12f, sub = 0, noise = 0, pw = 0.5f, glide = 0, drive = 0;
    float r1 = 1, i1 = 0, d1 = 0.4f, r2 = 1, i2 = 0, d2 = 0.1f;   // FM ratios, depths, decays
    bool pole4 = false, mono = false, strum = false;
    Voicing voicing = Voicing::Triad;
    int size = 4;                 // notes in a chord
    float hp = 0, lowDb = 0, midHz = 900, midDb = 0, highDb = 0;
    float cab = 0;                // Hz, how far up the loudspeaker of a guitar amplifier reaches; 0: the first cabinet
    float amp = 0, chorus = 0, trem = 0, tremHz = 5, leslie = 0, sat = 0, comp = 0;
    float rev = 0, dly = 0, width = 1;
    int poly = 14;
    BassCircuit circuit = BassCircuit::None;
};

const std::vector<Patch>& patches();
int patchIndex(std::string_view id);   // -1 when there is no such patch

}  // namespace mg
