// One sounding note.
#pragma once
#include "bank.h"
#include "dsp.h"
#include "patches.h"

namespace mg {

struct Block;

struct Note {
    int64_t start = 0;      // frame
    int64_t gate = 0;       // frames until release
    int channel = 0;
    float key = 60;
    float vel = 0.7f;
    float slide = 0;        // semitones the note starts away from its pitch
    float slideTime = 0.06f;
    float swell = 0;        // -1 fades out, +1 grows over the note
    float pan = 0;
    float mute = 0;         // the palm on the strings: darker and short
    float bend = 0;         // semitones, detunes the second take of a doubled guitar
    float legato = 0, arc = 0, nail = 0, thin = 0, rise = 0;
    const Contour* shape = nullptr;  // the weight of a drum in this kind of music
    bool steady = false;
    float under = 0;        // how loud the same tone is once more an octave lower
    uint8_t guest = 0;
    bool outgoing = false;  // queued before a manual jump
    double tape = 0, pace = 0;       // a recorded performance: the frame that belongs to the start of this note and how fast the beat runs through the recording
    float crowd = 0;                 // how much of it is heard a second time from the sides
    float loud = 0, front = 0;       // dB, how far in front of this band the performer stands, and what his strip adds to that after it has evened him out
    const Block* block = nullptr;    // what is performed
    bool spoken = false;             // by somebody who has no tune to keep
    bool minor = false;
    int parts = 0;                   // who sings along above (1) and below (2) the tune
    float choir = 0;                 // and how loud
};

class Voice {
public:
    bool active = false;
    bool outgoing = false;
    int channel = 0;
    uint64_t age = 0;
    float level = 0;        // recent loudness, to choose which voice may be cut
    int key = 0;
    bool released() const { return stage == 2; }

    void start(const Note& n, const Patch& p, std::shared_ptr<Bank> bank, uint32_t turn, int delay, float sr, uint64_t seed);
    void release(float seconds = -1);
    void handoff(float seconds, float overlap);
    void retire();
    bool goesOn(const Note& n, int delay) const;            // the same performance, one bar on
    void follow(const Note& n, int delay);
    void render(float* L, float* R, int n, float cutMacro);   // adds to the buffers

private:
    void finish();
    void sample(float* L, float* R, int n);
    void analog(float* L, float* R, int n);
    void clubBass(float* L, float* R, int n);
    void fm(float* L, float* R, int n);
    void pluck(float* L, float* R, int n);
    void organ(float* L, float* R, int n);
    void vocalCut(float* L, float* R, int n);
    void choir(float* L, float* R, int n);
    void effect(float* L, float* R, int n);
    void perform(float* L, float* R, int n);
    void keepUp();
    float tape(double at) const;
    int alike(int from, int goal, int reach, float& likeness) const;          // the frame around a place that looks most like another one
    bool strikes(int from, int to) const;
    float ease() const;
    void deepen(const float* l, const float* r, float* L, float* R, int n);
    void singAlong(float* L, float* R, int n, double lead, double step, float gain, float ramp);
    float envelope(int n);                                  // amplitude n frames later

    const Patch* p = nullptr;
    std::shared_ptr<Bank> bank;
    struct Take {
        const Zone* zone = nullptr;
        double pos = 0, end = 0;
        float gain = 0, rate = 0;
        void open(const Zone& z, float scale, float amount);
        void read(const Bank& data, float* left, float* right, int frames, float frequency);
    };
    void startSample(uint32_t turn, float nail);
    void alignAttack(Take& take);
    Take main, colour, resonance, tail;   // attack, neighbouring layer or mute, strings, release
    float vibrato = 0, legato = 0, arc = 0;
    float pressure = 0, colourHz = 0, settle = 0;
    float contact = 0, contactTime = 0, contactK = 0, low[2]{};
    float ringGain = 0, ringTime = 0;
    float palmLoss = 0, palmCut = 0;
    float layer = 0, layerTravel = 0;
    double head = 0, before = 0, beat = 0, pace = 0;        // where a performance is read, where it was read before it jumped, and where the beat of the band is
    float cross = 1, kin = 1, crowd = 0, goal = 1;           // how far it has gone from there to here, and how much the two look alike
    int calm = 0;
    // The same person once more at another pitch. The recording runs faster or slower and keeps jumping back to where the tune is.
    struct Mate { double head = 0, before = 0; float cross = 1, kin = 1, ratio = 1, want = 1, gain = 0, dull = 0; int calm = 0, place = -1000; };
    Mate mates[2];
    const Block* block = nullptr;
    bool minor = false, spoken = false;
    float lean = 0;                                         // semitones it runs higher to stay with the beat
    int parts = 0;
    float along = 0;
    bool damping = false, sieved = false;
    float under = 0, uph = 0, heard[2]{};                   // the octave below: how loud, where it is and how loud the tone above it is
    Rng rng;
    float sr = 48000, vel = 0.7f, amp = 1, base = 60, slide = 0, slideTime = 0.05f, swell = 0, mute = 0, panL = 0.7f, panR = 0.7f;
    float hz = 440, t = 0, macro = 1;
    int64_t gate = 0, gate0 = 1;
    int wait = 0, stage = 0;
    float env = 0, envStep = 0, relK = 0, fenv = 1;
    float ph[8]{}, ph2[8]{}, pan[8]{}, det[8]{}, sph = 0, vph = 0;
    float crisp[2][2]{};
    Warmth warmth;
    Svf f1[2], f2[2], fm3[3][2];
    Biquad lowCut;
    Mould mould;
    std::vector<float> ks;
    int ksW = 0;
    float ksLp = 0, ksDc = 0, ksDcx = 0;
    float n1 = 0, n2 = 0;
};

}  // namespace mg
