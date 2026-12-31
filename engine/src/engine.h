// Plays what the composer writes: voices, mixer and master. Everything runs on one thread, ahead of the speaker.
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include "bank.h"
#include "compose.h"
#include "singers.h"
#include "voice.h"

namespace mg {

float patchTrim(int patch);

// Mixer channel (NoteOut::ch / 2), independent of the instrument's active slot.
constexpr BandPart levelPart(int channel) {
    if (channel <= CPerc || channel == CTimp) return BandDrums;
    if (channel == CBass) return BandBass;
    if (channel == CLead || channel == CCounter || channel == CVoice) return BandLead;
    return BandBacking;
}

struct Meter { int64_t frame = 0; float chan[ChanCount]{}; float low = 0, mid = 0, high = 0; };
// Bar zero holds the original settings. Later entries are actual changes on the
// composer's clock, independent of slider events, load times and audio buffering.
struct Cue { int bar; Settings settings; };
using Timeline = std::vector<Cue>;
struct BarInfo { char section; int bar; double seconds; float energy; double bpm; float activity; unsigned parts = 0; int leader = -1, guest = -1, third = -1; char way = 0; };
struct Mark {
    int64_t frame = 0;
    double bpm = 120;
    float beats = 4;
    Info info;
    std::shared_ptr<const Timeline> timeline;
    int cue = 0, startKey = 0, revision = 0;
};

struct Struck { int64_t frame; Strike strike; };

// The five filters behind MixState::Tone.
inline void shadeWith(Biquad& q, int k, float sr, float db) {
    if (k == 1) q.peak(sr, 1580, db, 0.62f);
    else q.shelf(sr, k == 0 ? 165.f : k == 2 ? 4200.f : k == 3 ? 46.f : 9000.f, db, k == 2 || k == 4);
}

class Engine {
public:
    Engine(ReadFile read, int sampleRate, uint64_t seed, int loaders = 3, size_t budget = 190u << 20);

    // May be called from any thread.
    bool set(const Settings& s, int revision = 0);       // true if another genre takes the lead by it, with a piece of its own
    void setAndSkip(const Settings& s, int revision, bool prompt = false);
    void setLevels(int drums, int bass, int backing, int lead); // 0..150%, applied at the next audio block
    // Shares under a finger. How loud the genres are against one another follows at once, whatever is played already.
    // What they play follows with the set() after it.
    void lean(const std::vector<std::pair<int, float>>& shares);
    void sing(bool on) { voices_ = on; }                   // rap and singing, heard from the next bar
    void planRadio(const Settings& s, int id, int bars); // one edit on a phrase boundary, 0 for the next ready bar
    bool cancelRadio();                                  // true if the edit was still cancellable
    int radioLeft();                                     // composer's bars until the edit, -1 if none queued
    void skip();
    uint64_t reserveJump();                              // before preparing a jump in the background
    void replay(uint64_t pieceSeed, int key = -1, int startMode = FullIntro, double startBpm = 0,
                Timeline score = {}, int revision = 0, int generation = CurrentGeneration, int fromBar = 0, uint64_t ticket = 0);
    static std::vector<BarInfo> map(uint64_t seed, int key, int mode, double tempo, const Timeline& score, int generation);
    static std::vector<ChordBar> chordChart(uint64_t seed, int key, int mode, double tempo, const Timeline& score, int generation);
    void prepare();                                      // loads the instruments of the coming piece in the background
    bool prepared();
    bool busy();                                         // a wish that has not reached the music yet
    Cast coming();                                       // who leads and who visits in the music that was asked for last
    bool at(int64_t frame, Mark* mark, Meter* meter);    // what is heard at this frame of the output
    int struck(int64_t after, int64_t until, Struck* out, int most);   // the notes that began in between, for the eyes

    // Render thread only.
    void render(float* interleaved, int frames);
    void startOver();                                    // nobody heard the rest of the old piece and nobody will
    int64_t position() const { return pos; }
    int rate() const { return sr; }
    std::function<double()> slack;                       // seconds of sound still waiting in the output buffer; empty = no hurry

    BankStore store;
    std::function<void(const BarOut&, int64_t)> onBar;    // tests and tools listen here
    void solo(uint32_t parts) { solo_ = parts; }           // tools only: a mask of the parts that are heard
    int voicesPlaying() const { return playingNow; }
    float loudness() const { return agcMeasured; }

private:
    struct Channel {
        const Patch* p = nullptr;
        Biquad hp, lowS, midP, highS;
        Biquad shade[5];                                 // in a mix: what the tone of its own genre has more or less than that of the whole desk
        float shaded[5]{};                               // the same in decibels
        bool known = false, mixed = false;               // whether they are set for whoever plays here, and whether they do anything
        Amp amp;
        Chorus chorus;
        Compressor comp;
        Warmth warmth;
        Silk silk;
        float near = -9;                                 // dB, how loud an s may be next to the rest of the voice
        float under = 0;                                 // the octave below a bass
        float lean = 1;                                  // what moved shares did to it last
        Smooth gain, cut, panL, panR, rev, dly, front{1, 1};
        float tremPh = 0, leslie = 0;
        float wobRate = 0, wobDepth = 0;
        float level = 0;
        int quiet = 1 << 20;
        bool old = false;                                // its part already plays on the other slot
        bool solo = false;                               // stands in front like the tune, whatever its number
        uint8_t guest = 0;                               // which of the genres in the mix played its last note
        int strokes = -1, singer = -1;
        float tune = 0;                                  // semitones, how the drums were tuned for this piece
        std::array<uint32_t, 128> takes{};
        std::string bank;
        std::shared_ptr<Bank> data;
    };
    struct Pending { int64_t frame; uint64_t order; Note n; uint32_t take; bool operator<(const Pending& o) const { return frame != o.frame ? frame > o.frame : order > o.order; } };
    struct Change { int64_t frame; int chan; AutoKind kind; float value; float frames; };

    void setUp();
    void compose(bool early = false);
    void block();
    void releaseOld(int64_t at);
    void configure(Channel& c, const ChannelSet& s, int64_t at);
    void start(const Note& n, int delay, uint32_t take);
    void speak(const Note& n, int delay);

    int sr;
    Composer composer;
    std::mutex m;
    Settings pending;
    bool hasPending = false;
    bool wantSkip = false;
    // The render thread tests this once per refill. The command itself
    // and its bank list are read only under m.
    std::atomic<bool> promptSwitch{false};
    double promptAt = 0;                                       // the frame at which it was asked for
    std::vector<std::string> switchBanks;
    uint64_t wantReplay = 0;
    int replayKey = -1, replayMode = FullIntro;
    int replayGeneration = CurrentGeneration;
    double replayBpm = 0;
    std::shared_ptr<const Timeline> requested, timeline;
    struct Jump {
        Composer score{0};
        BarOut first;
        int cue = 0, startKey = 0, revision = 0;
        bool editAfter = false;
        Jump(uint64_t seed, int key, int mode, double tempo, const Timeline& timeline, int generation, int target, bool sings);
    };
    std::unique_ptr<Jump> jump;
    uint64_t command = 0;
    uint64_t playingSeed = 0;
    int nextPieceBar = 0, cue = 0, startKey = 0;
    int pendingRevision = 0, revision = 0;
    struct Radio {
        Settings settings;
        int revision;
        int64_t due;
        bool immediate;
        bool waiting = false;
        uint64_t seed = 0;
        std::vector<std::string> banks;
    };
    std::optional<Radio> radio;
    int64_t streamBar = 0, lastRadio = -1; // index of the next bar across pieces, and the last actual radio edit
    int sectionBar = 0, sectionLeft = 0, pieceLeft = 0;
    int64_t radioTarget() const;
    uint64_t radioSeed() const;
    bool warmRadio() const { return radio && radio->due <= streamBar + 3; } // four bars ahead
    void resetRadio();
    std::vector<std::string> wanted();
    void setLocked(const Settings& s, int revision);
    void skipLocked();
    void ask();                         // for the instruments of the coming music
    std::vector<std::string> ahead;     // those of the next piece, asked for before this one ends                   // instruments of what will play next
    double waited = 0;
    bool composed = false;

    std::atomic<int64_t> pos{0};
    uint32_t solo_ = 0;
    std::atomic<uint32_t> levels{0x64646464u}; // four percentages, 100% each
    std::atomic<bool> voices_{true};
    std::array<std::atomic<float>, 256> leaning_{};             // the shares by the number of the genre
    std::atomic<uint32_t> leans_{0};                           // how often somebody moved them
    uint32_t pendingLean = 0, composedLean = 0;                // and how many of these moves the wish and the music know of
    float leanDb[3][4]{};
    Smooth faders[4], effectReturn;
    bool movingFaders = false;
    double nextBar = 0;
    uint64_t order = 0;
    uint64_t firstIncoming = 0;
    int64_t releaseAt = -1;
    std::priority_queue<Pending> queue;
    std::vector<Change> changes;
    std::vector<std::pair<int64_t, MixState>> mixes;
    std::vector<std::pair<int64_t, std::pair<double, double>>> tempi;   // bar start -> (frames per beat, beats before)
    double beatFrames = 24000, barStart = 0;
    MixState mix;
    float mixNow[MixCount]{};
    float lowDb = 0, presenceDb = 0, airDb = 0, spreadNow = 0, subDb = 0, topDb = 0;
    Channel ch[ChanCount * 2];
    std::vector<Voice> voices;
    uint64_t age = 0;
    std::atomic<int> playingNow{0};

    float duck = 1, duckT = 10, duckLen = 0.3f;
    Reverb hall, room, ring;
    EarlyReflections walls;
    Spread spread;
    Chest chest;
    Tape tape;
    Press press;
    Sampler sampler;
    Biquad ageTop, ageLow;   // the upper and lower end of an old recording
    float tapeNow = 0, oldNow = 0, pressNow[3]{}, aroundNow = 0, loopNow = 0, levelNow = 0, loudNow = 0, sidesNow[2]{}, ringNow = 0;
    EchoDelay echo;
    Biquad tiltLow, tiltHigh, busBody, kLow, kHigh;
    Biquad tiltSub, tiltTop;
    Biquad rumble, centre;                                     // what only moves the cones, and the bass that leaves the middle
    Biquad wideMid, wideTop, ringCut;                          // how far the record reaches to both sides, and what the air around it hears
    Biquad hallCut, roomCut, echoCut, backingEq;
    float leadFocus = 0;
    Biquad pocketBand, pocketKit, earLow, earHigh;             // the band steps back for whoever has to be heard through it
    float making = 0, aheadNow = 0, coverNow = 0;
    float drumAttack = 12, drumRelease = .25f, drumColour = 0, drumRoom = 1;
    Compressor glue, drumGlue;
    Limiter limiter;
    double kSum = 0, beforeFaders = 0, afterFaders = 0;
    int kCount = 0;
    float agcDb = 0, agcNow = 0, outNow = 0, wholeNow = 1, agcMeasured = -20, agcShort = -30, agcPower = 0, expressionDb = 0;
    float stageDb = 0, stageNow = 0, stageEase = 0;            // what brings a visiting band to the loudness of the one before it
    bool stageOn = false;
    uint32_t songWho = 0;                                      // the song the matcher works on
    uint32_t stageWho = 0;                                     // the band it was measured on
    int guestNow = -1, nextGuest = -1;                         // whose instruments were asked for
    float buf[2][kBlock]{};
    float out[2 * kBlock]{};
    int have = 0, used = 0;
    float decayNow = -1;

    std::mutex mm;
    std::deque<Mark> marks;
    std::deque<Struck> strikes;
    std::vector<Meter> meters;
    size_t meterAt = 0;
    Meter acc;
    int accBlocks = 0;
};

}  // namespace mg
