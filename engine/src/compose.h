// The composer: turns settings and a seed into an endless stream of bars.
#pragma once
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include "idiom.h"
#include "manners.h"

namespace mg {

enum Mood : int { MoodAuto = -1, Cheerful, Warm, Melancholic, Dark, Dreamy, Epic, Calm, Tense, MoodCount };
enum RhythmChar : int { RhythmAuto = -1, Steady, Syncopated, Swinging, HalfTime, RhythmCount };
enum BandPart : int { BandDrums, BandBass, BandBacking, BandLead, BandHarmony, BandCount };
// Texture and song form always come from the mix.
inline constexpr BandPart roleBand[RoleCount] = {
    BandDrums, BandDrums, BandDrums, BandDrums, BandBass, BandBacking, BandBacking,
    BandBacking, BandBacking, BandLead, BandBacking, BandCount, BandHarmony, BandCount
};
bool supportsBandPart(const Style& style, BandPart part);

struct Singer;

struct Settings {
    std::vector<std::pair<int, float>> styles;                 // style index and weight
    float bpm = 0;                                             // 0 = automatic
    int mood = MoodAuto, rhythm = RhythmAuto;
    float traits[TraitCount]{-1, -1, -1, -1, -1, -1, -1, -1};   // 0..1, -1 = automatic
    float variety = -1, surprise = -1, reverb = -1, bass = -1, swing = -1;
    int morphBars = 0;                                         // 0 = automatic
    int key = -1, mode = -1, metre = -1;
    uint32_t families = 0;                                     // allowed instrument families, 0 = all
    int band[BandCount]{-1, -1, -1, -1, -1};                   // pinned style indices, -1 = automatic
    bool operator==(const Settings&) const = default;
};
const std::vector<const char*>& familyNames();                 // order of the bits in Settings::families

// Channels of the mixer: every part has two, so a new instrument comes in while the old one still rings.
enum Chan : int { CKick, CSnare, CHats, CCym, CPerc, CBass, CComp, CComp2, CPad, CArp, CLead, CCounter, CStab, CTex, CRiser, CImpact, CTimp, CVoice, ChanCount };

struct NoteOut {
    float beat, dur;
    int ch;
    float key, vel, slide = 0, slideTime = 0.06f, swell = 0, pan = 0, ms = 0, mute = 0;
    float legato = 0, arc = 0;   // connected attack and a swell within one bow or breath
    float nail = 0;              // nail contact on a plucked string
    float scatter = 0;           // independent velocity noise in the original written part
    float thin = 0;              // Hz, the low cut of the microphone over a cymbal
    float rise = 0;              // s, how softly the note begins
    uint8_t guest = 0;           // whose player this is: 0 the genre that leads, 1 the second one, 2 the third
    float from = 0, stride = 1;  // words: beats into the block (key) of the performer, and how many of its beats pass in one of the band's
    float shift = 0, crowd = 0;  // words: semitones, and how much of a crowd joins in
    float loud = 0, front = 0;   // words: dB against the desk, and in a mix how much further in front than at home
    int singer = -1;             // words: who performs them
    int parts = 0;               // words: who sings along above (1) and below (2) the tune
    float choir = 0;             // and how loud
};
struct ChannelSet { int ch; int patch; std::string bank; float gain, pan, rev, dly, low = 0, high = 0, corner = 5000; int strokes = -1; float tune = 0; bool solo = false; float silk = -9, under = 0; };   // solo: heard like the tune, on any channel
// How the drums of a given kit begin and die away in one genre, against the bare recording.
struct Strokes { const char *style, *kit; Contour kick, snare, hats; };
const Strokes& strokesAt(int index);
std::string_view kitName(std::string_view bank);                // "syn:909:12" is a 909
int strokesFor(std::string_view style, std::string_view bank);  // -1 when the kit stays as it is
// The day a piece was recorded. The desk of a genre is the middle of many records and no two of them sound the same,
// so every piece departs from it a little: its tone, its levels, the size of its room and how the drums were tuned.
struct Session {
    uint64_t seed = 0;
    float low = 0, presence = 0, air = 0, spread = 0, room = 0, glue = 0;
    float fader[ChanCount]{}, weight[ChanCount]{}, shine[ChanCount]{}, tune[ChanCount]{};
    static Session of(uint64_t seed, bool bold = false);
};
enum class AutoKind : uint8_t { Cut, Gain, Wobble };
struct Auto { float beat; int chan; AutoKind kind; float value, beats; };   // chan = part, both slots follow
struct MixState {
    float lowDb = 0, presenceDb = 0, airDb = 0, spread = 0;
    float subDb = 0, topDb = 0;                              // the lowest octave and everything above nine kilohertz
    float tape = 0, old = 0;     // how much the pitch wavers, and how old the recording sounds
    float press[3]{};            // how evenly the lows, the middle and the top are filled
    float around = 0;            // the whole band in one small room
    float loop = 0;              // the band cut from an old record, the drums and the bass on top
    float level = 0;             // dB from this genre's own level to full loudness, known before its first note
    bool levelled = false;       // the matcher only has to finish what the level above began
    uint32_t song = 0;           // a number for each piece
    float loud = 0;              // how much louder than the matcher's level the record leaves, dB
    float sides[2]{};            // how much wider or closer the middle and the top of it stand, dB on the sides
    float ring = 0;              // how loud a bright room rings on around the top
    float drumAttack = 12, drumRelease = .25f, duckBeats = .72f;
    float drumColour = 0, drumRoom = 1;
    float echoSend[ChanCount]{}; // additive throws on individual instruments, scoped to this bar
    float v[MixCount]{}, delayBeats = 0.75f, expressionDb = 0;
    bool breakdown = false, clarity = false;
    uint64_t ahead = 0;          // channels that have to be heard through the band
    float clear = -99;           // how far above it their middle has to stand, dB
    uint32_t stage = 0;          // another band stands in for the usual one, as loud as that: a number for each guest and piece
    int genres[3]{-1, -1, -1};   // who plays, and how much louder or softer each of them is for his share, dB
    float tilt[3]{};
    uint32_t lean = 0;           // the engine's: the last move of the shares by hand that these bars know of
    int bands = 0;               // how many genres play together, and the tone each of them has in a song of its own
    struct Tone { float db[5]{}; } own[3];
};
// What the desk does to everything but the voices: lows, middle, highs, the lowest octave and the very top, dB.
inline MixState::Tone toneOf(float bright, float low, float presence, float air, float sub, float top) {
    return {{(.5f - bright) * 1.5f + low, presence, (bright - .5f) * 9 + air, sub, top}};
}
inline MixState::Tone toneOf(const MixState& m) { return toneOf(m.v[MBright], m.lowDb, m.presenceDb, m.airDb, m.subDb, m.topDb); }
// What a share does to the level of a genre among so many others: 60 to 40 is three decibels, 80 to 20 ten, 90 to 10
// fifteen. Most of it is the smaller one stepping back, or the bigger one would drown its own drums. The beat, the bass
// and the words carry everybody else, so they move less.
float tiltOf(float share, int others);
float tiltAt(float tilt, int channel);

enum PieceStart : int { FullIntro = 0, FirstPiece = 1, SkippedIntro = 2 };

// Saved pieces keep the composer they were written with. Fresh pieces always use the current one.
inline constexpr int ClassicGeneration = 1, PhraseGeneration = 2, DrumGeneration = 3, FormGeneration = 4;
inline constexpr int EnsembleGeneration = 5, MotifGeneration = 6, DynamicsGeneration = 7;
inline constexpr int MixGeneration = 8;
inline constexpr int StyleGeneration = 9;
inline constexpr int PlayerGeneration = 10;
inline constexpr int GenreGeneration = 11;
inline constexpr int SceneGeneration = 12;
inline constexpr int GuestGeneration = 13;
inline constexpr int ShareGeneration = 14;
inline constexpr int VoiceGeneration = 15;
inline constexpr int SongGeneration = 16;
// A singer visits other bands, too, and a genre that has few songs plays more on its own.
inline constexpr int RepertoireGeneration = 17;
// The band replies to a singer between the lines.
inline constexpr int ReplyGeneration = 18;
// Several genres are one band, with players of all of them in every bar. Before, they took turns.
inline constexpr int BandGeneration = 19;
// They listen to one another: one rhythm for all of them at a time, room for whoever speaks, and shares that one can hear.
inline constexpr int AccordGeneration = 20;
// Every piece of a genre has another line-up: who plays, in which studio and how fast. Each of them was listened to beforehand.
inline constexpr int LineUpGeneration = 21;
// The shares deal out the beat as well, not only who writes a piece.
inline constexpr int DealGeneration = 22;
inline constexpr int CurrentGeneration = DealGeneration;

// Who makes a piece when several genres were chosen. One of them writes the form and the chords, the others join it with
// their players. The shares are odds: a genre with 60 % writes six pieces out of ten. The same seed and shares always
// give the same company, and a genre that gains never loses its place by that.
struct Cast {
    int leader = -1, guest = -1, third = -1;
    float share = 0;                                           // of the guest, between the two of them
    int beat = -1;                                             // whose rhythm the piece moves in, since DealGeneration. It may be somebody without a drummer
    float bpm = 0;                                             // of a piece that plays already
    int key = -1;                                              // and its key, for somebody who comes into it in the middle
    bool minor = false;
    int voice[2]{-1, -1}, of[2]{-1, -1};                       // who performs in it, and for which genre
    bool operator==(const Cast& o) const { return leader == o.leader && guest == o.guest && third == o.third && share == o.share; }
};
Cast castOf(const std::vector<std::pair<int, float>>& styles, uint64_t seed);
int beatOf(const std::vector<std::pair<int, float>>& styles, const Cast& present, uint64_t seed);
float driveOf(int genre);                                      // how much its drums carry the others, 0 for a genre that has none

struct ChordChange {
    float phase;                     // position within the sounding bar, including swing
    int root, bass;                  // absolute pitch classes, C = 0
    uint16_t mask;
    bool sharps;
    std::string name;
};

struct ChordBar {
    int metre;
    std::vector<ChordChange> changes; // always starts at phase zero
    const ChordChange& at(float phase) const;
};

// One audible stroke for the eyes: who played it, what it was and how much it stands out.
struct Strike {
    enum Kind : uint8_t { Kick, Snare, Light, Bass, Chord, Tune };
    float beat = 0, ms = 0;
    float strength = 0;                                        // 0–1
    uint8_t kind = Light, key = 60;
    uint8_t guest = 0;                                         // whose it is, as in NoteOut
};

struct Info {
    int piece = 0, bar = 0, bars = 0, pieceBar = 0, pieceBars = 0, key = 0, mode = 0, metre = 4, home = 0;   // key = of this section, home = of the piece
    char section = 'i';
    float energy = 0, morph = 1;
    float valence = 0.5f, liveliness = 0.5f;                   // of the whole piece; its title is made of them
    uint64_t seed = 0;
    int startMode = FullIntro;
    int generation = CurrentGeneration;
    double startBpm = 0;                                       // before the first bar's tempo glide and rubato
    std::string title, chord;
    std::shared_ptr<const ChordBar> harmony; // share the full bar across playback cursor reads
    int patch[ChanCount]{};                                    // -1 = silent in this bar
    int source[RoleCount]{};                                   // which style each part comes from
    int assigned[RoleCount]{};                                 // includes parts resting in this bar
    int leader = -1, guest = -1, third = -1;                   // the genres of the piece, -1 = nobody
    char way = 0;                                              // what the guest does in this bar, a letter of duet.cpp
    int singer = -1;                                           // who raps or sings in this bar, see singers.h
    bool voiced = false;                                       // somebody does so in this piece, or would if the listener wanted it
};

struct BarOut {
    double bpm = 120;
    float beats = 4;
    std::vector<NoteOut> notes;
    std::vector<ChannelSet> sets;
    std::vector<Auto> autos;
    MixState mix;
    Info info;
};
std::vector<Strike> strikesOf(const BarOut& bar);             // in order, chords and rolls as one

struct Spec {   // the settings with everything automatic filled in
    int src[RoleCount]{};
    bool locked[BandCount]{};
    float traits[TraitCount]{}, mix[MixCount]{};
    float s8 = 0, s16 = 0, hum = 0.2f, lay = 0, bpm = 120, variety = 0.4f, surprise = 0.3f;
    float crash = 0.5f, rise = 0, vinyl = 0, air = 0, bright = 0;
    float stretch[RoleCount]{};
    bool blend = false, pianoPop = false;
    float pianoShare = 0;
    bool currentBook = false, produced = false, scenes = false, bold = false;    // bold: the line-ups may differ more from one another
    int tune = -1;                          // phrasing can belong to a different style than the performer
    int colour = -1;                        // a smaller influence, expressed as phrasing or articulation
    float colourWeight = 0, rhythmLevel = 1;
    float share[RoleCount]{};
    int lead = 0;                                              // heaviest style
    bool pinned() const { return std::any_of(std::begin(locked), std::end(locked), [](bool x) { return x; }); }   // somebody chose a player by hand
};

extern float kSession;               // tools only: 0 records every piece on the same day
extern bool kVisitors;               // tests only: false leaves the regular band of a genre on its own
extern char kWay;                    // tools only: what the guest of a piece does all the time, 0 = as it fits
extern char kOnly;                    // tools only: b plays just the leading genre of a piece, 1 and 2 one of the others, g all of those
extern float kTweak[ChanCount];
extern int kLineUp;                  // tools only: everybody plays in the line-up of this number, 0 = as the seed deals them

struct Stage;
struct Block;
struct Soloist;
class Composer {
public:
    explicit Composer(uint64_t seed, int generation = CurrentGeneration) : root(seed), newest(generation) {}
    void set(const Settings& s);                               // music turns into it from the next bar on
    const Settings& settings() const { return want; }
    BarOut next();
    void skip() { forced = 0; wantSkip = true; }               // a new idea from the next bar
    void replay(uint64_t pieceSeed, int inKey = -1, int startMode = FullIntro, double startBpm = 0,
                int generation = CurrentGeneration);
    void resume(Composer&& prepared, BarOut& entry);
    static Spec preview(const Settings& s, int version = CurrentGeneration);                    // what "automatic" means for these styles
    static std::vector<std::string> banks(const Settings& s, uint64_t pieceSeed, int generation = CurrentGeneration, Cast now = {});  // recorded instruments a piece may use
    std::vector<std::string> openingBanks(const Settings& s) const; // actually played on a manual skip
    uint64_t seedOf(int piece) const { return seedOf(piece, want); }
    bool joins = false;                                        // this band joins a piece that another genre has written
    uint64_t lineUp(int genre) const;                          // the seed that everything about the players of a genre is drawn from
    uint64_t lineUp(const std::vector<float>& w) const { return lineUp((int)(std::max_element(w.begin(), w.end()) - w.begin())); }
    uint64_t seedOf(int piece, const Settings& s) const;       // of a piece that would begin with these settings
    void ponder() const;                                       // looks for the next piece bit by bit while this one plays
    bool opensWithSong(int genre) const;                       // whoever chooses it hears it sung first. Where somebody raps there are words all the time
    int songAt(int genre, const Settings& s, int count) const; // the singer of the piece with this number of a listening, -1 when the band has it for itself
    // What somebody says or sings in a piece: which of his blocks, and for how many bars. Of a seed it can be asked beforehand.
    struct Said { int singer = -1, block = -1, bars = 0, piece = 0; };
    std::vector<Said> said() const;
    static std::vector<Said> wordsOf(const Settings& s, uint64_t pieceSeed);
    static float worn(const std::vector<Said>& words, const std::vector<Said>& heard, int piece);       // how much of it was heard lately, 0–1
    // Several seeds may be equally right for everything else. The one is taken whose words were heard the longest ago.
    struct Pick { int tried = 0; float least = 9; uint64_t best = 0; bool done = false, sung = false; };
    static void weigh(Pick& p, uint64_t seed, const Settings& s, const std::vector<Said>& heard, int piece);
    static bool speaks(const Settings& s, int generation = CurrentGeneration);                          // whether there is anything to choose from
    int version() const { return generation; }
    int pieceIndex() const { return pieceNo; }
    Cast casting(int comes = -1) const;                                                             // who leads this piece and who visits it, now or when somebody else comes
    int expected() const { return visit.next >= 0 && visit.until - pieceBar <= 12 ? visit.next : -1; }   // the guest who takes over soon
    bool enabledChannel(int chan) const { return slots[chan].on || seats[chan].taken || (chan == CVoice && (vocal[0].singer >= 0 || vocal[1].singer >= 0)); }
    bool turnsOver(const Settings& s) const;                   // these shares put another genre in the lead
    std::function<bool(const std::string&)> ready;             // asked before an instrument changes; empty = always
    bool sings = true;                                         // the listener wants to hear people rap and sing. No part of a score, it can change in any bar

private:
    struct Section {
        char letter;
        int bars;
        float energy;
        int turn;
        bool openingHook = false;
        float peak = -1;  // 0..1 across full choruses and drops, -1 elsewhere
    };
    using BarChords = std::vector<std::pair<float, Chord>>;
    struct Mel { float pos, dur; int pitch; float vel; float slide = 0; bool strong = false; };
    struct Material {
        std::vector<BarChords> chords;
        Mode mode = Ionian;
        int key = 0;
        char letter = 'a';
        std::vector<Mel> theme, phrase;
        int themeBars = 8, themeKey = 0, phraseStart = -1;
        int leadSrc = -1, harmSrc = -1, leadPatch = -1;
        bool themed = false, lockedHarmony = false;
    };
    struct Slot {
        int patch = -1, planned = -1;
        std::string bank;
        int side = 0;
        bool on = false;
        float gain = 0;
        int profile = -1, strokes = -1;
        uint64_t session = 0;
    };
    struct Unit { std::vector<Mel> n; };
    struct MotifNote { float pos, dur; int steps; bool accent = false; };

    static void arrangeStyles(Spec& o, const std::vector<float>& w, float sum);
    void shapePiano(BarOut& o);
    void colourPhrase(BarOut& o);
    static Spec resolve(const Settings& s, const std::vector<float>& w, uint64_t seed, int generation, bool plain = false);
    static int choosePatch(const Settings& s, const Spec& sp, Role r, uint64_t seed, int avoid, std::string* bank);
    void newPiece();
    void legacyForm(const Style& style, Rng& r);
    void pickInstruments(BarOut& o, bool all);
    void setSlot(BarOut& o, int chan, int patch, const std::string& bank, float gainDb);
    Material& material(char letter);
    void planHarmony(Material& m, char letter);
    bool singHarmony(Material& m, char letter);
    const BarChords& chordsAt(int barInSection);
    const BarChords& under(const Material& m, int barInSection) const;    // the chords of the section, or those of a tune that somebody sings there
    BarChords chordsAfter();
    Chord chordAt(const BarChords& b, float beat) const;
    std::vector<Mel> makeTheme(const std::vector<BarChords>& ch, uint64_t seed, char letter, int bars, float dens, float leap, int lo, int hi, float centre, LeadKind kind, const std::vector<Pattern>& cells, float stretch, Mode mode);
    Unit makeUnit(const std::vector<BarChords>& ch, int bar0, int bars, Rng& r, float dens, float leap, int lo, int hi, float centre, const std::vector<Pattern>& cells, float stretch, int start, int contour, bool cadence, Mode mode);
    Unit varyUnit(const Unit& u, const std::vector<BarChords>& ch, int bar0, int shift, int lo, int hi, bool cadence, Rng& r, Mode mode);
    void phrase(Material& m, const Style& style, const Patch& patch);
    void makeMotif();
    int melodyStyle() const;
    void pianoBacking(BarOut& o);
    void stagePiano();
    void perform(BarOut& o);
    int producerOf(int channel) const;
    void holdBass(BarOut& o) const;
    void cutLows(BarOut& o) const;
    void productionFor(BarOut& o, int owner);
    void islands123(BarOut& out, int owner);
    void rap123(BarOut& out, int owner);
    void guitar123(BarOut& out, int owner);
    void exchanges(BarOut& out, int owner);
    void foreground(BarOut& out, int owner);
    void direct(BarOut& o, int owner);
    void balance(MixState& mix) const;
    void combineParts(BarOut& o);
    bool club(BarOut& o, int owner);
    void electronic(BarOut& o, int owner);
    void song(BarOut& o, int owner);
    void band(BarOut& o, int owner);
    void recital(BarOut& o, int owner);
    void roots(BarOut& o, int owner);
    void guitars(BarOut& o, int owner);
    friend struct Stage;
    friend struct Soloist;
    bool scene(BarOut& o, int owner);

    // ---- a guest of another genre (duet.cpp)
    struct Tone { float at, dur; int key; float vel; };
    using Tones = std::vector<Tone>;
    enum class Way : char { Rest = '-', Colour = 'c', Answer = 'a', Shadow = 's', Front = 'f', Trade = 't', Together = 'u', Stage = 'g' };
    enum class Company : char { Whole, Over, Alone };          // on the stage: the guest's whole band, its players over the leader's beat, its players without any
    struct Reply { float at = -1; int phrase = -1; bool cut = false; };   // when in the bar the answer begins and which bar of the guest's own tune it is
    struct Page {                                              // what a guest reads: a section of its own over somebody else's chords
        char letter = 'b';
        std::vector<BarChords> chords;
        Mode mode = Ionian;
        int key = 0, home = 0, turn = 0, id = 0;
        float energy = 0, peak = -1;
        unsigned needs = 0;                                    // roles that must not rest
    };
    struct Clock {                                             // and whose time it keeps
        bool on = false;
        float s8 = 0, s16 = 0, hum = 0, lay = 0;
        double bpm = 120;
        int pulse = -1, page = -1;                             // pulse: 0 with a drummer, 1 with a machine, 2 free
        unsigned needs = 0;
    };
    struct Plan {                                              // what the two do in the next bars, at most eleven
        Way way = Way::Rest;
        size_t sec = ~size_t(0);
        int from = 0, bars = 0;
        int phrase = 0;                                        // where in its own tune the guest begins
        int habit = -1, lift = -1, also = -1, aside = -1;      // which of its habits come along, one or two, and the chairs they sit on
        bool beat = false, bass = false, thirds = false, below = true;
        float swing = .5f;                                     // where the second half of the leader's beats falls
        char letter = 'b';                                     // the section of its own piece its tune comes from
        std::vector<int> turn;                                 // who carries the tune: 0 the leader, 1 the guest, 2 both
        std::vector<Reply> reply;
        std::vector<bool> stops;                               // the band falls silent and leaves the soloist alone
        bool rests[ChanCount]{};                               // parts of the band that make room
        Page tune, band;
        int who = 1;                                           // which of the guests it is
        Company company = Company::Alone;
        bool theme = false, enters = false, leaves = false;    // the guest plays the leader's tune, comes in, hands back
    };
    struct Visit {
        std::vector<Composer> voice, band;                     // the guest twice, as the soloist and as the player of its habits: whole composers of their own genre
        ChannelSet desk[ChanCount]{};
        std::string house;                                     // the drums of the genre that wrote the piece
        float pace = 1;                                        // 2: two of its bars fit in one of the leader's
        bool ready = false;
        float given = 0, passed = 0;                           // bars in which the guest carried the tune, and all of them
        int fronts = 0, takeovers = 0, lastTone = 0, lastAbove = 0, pages = 0;
        bool heard = false, stated = false, inside = false;
        Way last = Way::Rest;
        std::map<char, Way> course;
        std::map<char, std::vector<Tones>> own;                 // its tune in every section, read for its rhythm
        std::vector<Habit> habits;                             // what it can play along
        std::map<char, std::array<float, 8>> fit;              // and how well that sits in every section of the leader
        std::vector<char> board;                               // whose every bar of the piece is: l the leader's, g the guest's, t both (storyboard.cpp)
        float along = 1;                                       // how much of the guest there is in the leader's bars
        bool asked = false;                                    // somebody has just asked for more of it
        int came = -1, until = 0, next = -1;                   // the bar in which it came, in which the next guest takes over, and who that is
        bool follows = false;                                  // the guest before it has just been on the stage
        int stages = 0, staged = -9, page = 0;                 // how often it had the stage, the last such bar and where its music goes on
        float rings = 0;                                       // how far its last notes there reach into the next bar
        float s8 = 0, s16 = 0, hum = 0, lay = 0;               // its own time
    };
    struct Seat { bool taken = false, back = false; int side = 0, from = -1; float gain = 0; ChannelSet own{}; int patch = -1; std::string bank; };
    Cast cast;
    Plan plan;
    Visit visit;                                               // of the second genre
    Visit other;                                               // and of the third, since BandGeneration
    Clock clock;
    Seat seats[ChanCount];
    std::vector<float> credit, calls;                          // what every genre is still owed of the lead and of the visits
    std::map<std::pair<int, int>, float> turnsOfBeat;          // and of the beat, in all pieces (-1) and in those that one of them has written
    int fresh = -1;                                            // a genre just asked for leads the next piece
    std::vector<std::pair<int, float>> written;                // the shares this piece was written for
    BarOut play();
    void turnPage();
    int claimed(const Settings& s) const;
    Cast turnOf(int piece, const Settings& s) const;
    void welcome(const Settings& s, std::vector<float>& w);
    void castPiece();
    int sharedMetre(int drawn) const;
    void prepareGuest();
    void invite();
    void pack(BarOut& o);                                      // everything the guest may need during the piece
    void planVisit(char stand = 0, int most = 0);
    std::array<float, 3> leaning() const;
    std::vector<int> lineUp() const { return lineUp(have); }
    std::vector<int> lineUp(const Settings& s) const;
    void planRelief();
    void relieve();
    void drawBoard();
    void tellStory();
    void planStage(int bars);
    bool onStage(int from) const;                              // does this player of the guest come on the stage at all
    void join(BarOut& o);
    bool joinEarly(BarOut& o);                                 // while the guest's instruments are still loading
    Page pageFor(char letter, int from, int at, int total, unsigned needs);
    BarOut recite(const Page& page, int from);
    BarOut visitBar(std::vector<Composer>& who, const Page& page, int from, bool own = false);
    void take(BarOut& o, int chan, int from, float gain, bool solo);
    void release(BarOut& o, int chan);
    int sideNow(int chan) const { return seats[chan].taken ? seats[chan].side : slots[chan].side; }

    // ---- players of several genres in one band (together.cpp)
    struct Chair { int who = 0, from = -1, shift = 0; };       // 0 a player of the leading genre, 1 and 2 one of the others, what he plays in his own band and how many semitones away
    struct Layout {                                            // who plays in a section
        size_t sec = ~size_t(0);
        Chair chairs[ChanCount];
        bool rests[ChanCount]{};                               // players of the leading genre who have the section off
        int known[3]{-1, -1, -1};                              // the chair of what each genre is known by
        Page page[2];
        // Levels, LUFS and decibels: the fader everything is counted from, how much quieter so many players have to be, what
        // the players of every genre, the bass, what lies at the bottom and the band's own soloist add to their faders, and how loud it all is without a voice or a tune.
        // Since DealGeneration the drummer, too: he is hit harder or less often than at home when the rhythm is somebody else's.
        float base = 0, level = 0, body[3]{}, bass = 0, ground = 0, lead = 0, rest = -15, kit = 0;
        // Since AccordGeneration: what everybody's share does to his level, the bars of the section this is meant for, whose
        // rhythm they have, the player whose figure the others take up, and where somebody else has the last word.
        float tilt[3]{};
        int from = 0, until = 0, rule = 0, model = -1, reply = -1, answers = 0;
        float strokes[ChanCount]{};
        bool held[ChanCount]{};
        unsigned drums = 0;                                    // which channels of the drums are in his kit, some have only congas or no snare
        bool bare = false;                                     // the borrowed drummer waits for a louder part
        int stop = -1;                                         // the bar in which the band leaves the last words alone, and from which beat
        float stopAt = 0;
    };
    struct Aside;
    Layout layout;
    int beat = 0, low = 0, drummer = -1;                       // whose drummer and whose bass player this piece has, and the genre of the first
    int bassist = 0;                                           // since AccordGeneration somebody else may play the bass for a few bars, low
    int keeper = 0;                                            // who keeps the time. Without drums of his own he borrows a drummer, who then only follows
    float groove = .5f;                                        // where their second half of a beat falls
    Clock timing;                                              // the time the drummer keeps, in beats of the leading genre
    bool regrouped = false;                                    // somebody has come or left
    float trimmed[ChanCount]{};                                // what a player of the leading genre has on top of his own fader
    bool together() const { return generation >= BandGeneration && cast.guest >= 0; }
    int guests() const { return (cast.guest >= 0) + (cast.third >= 0); }
    int genreOf(int who) const { return who == 0 ? cast.leader >= 0 ? cast.leader : spec.lead : who == 1 ? cast.guest : cast.third; }
    int numberOf(int genre) const { return genre == cast.guest ? 1 : genre >= 0 && genre == cast.third ? 2 : 0; }
    void swapGuests() { std::swap(visit, other), std::swap(cast.guest, cast.third); }
    float paceAt(int genre, float tempo) const;
    float strain(int genre, float tempo) const;
    Cast stays(const Cast& present, const Settings& s) const;
    void regroup(const Settings& s, std::vector<float>& w);
    void recast();
    void castRhythm();
    void prepareBand();
    void seatBand();
    void unite(BarOut& o);
    bool uniteEarly(BarOut& o); void rebalance(BarOut& o);

    // ---- and how they listen to one another (accord.cpp)
    struct Heard { NoteOut note; int who, from; };             // a note of the band, whose player has it and what he is in his own band
    struct Beat { float at, weight, room; };                   // a stroke of a rhythm: when, how strong and how long until the next one
    using Figure = std::vector<Beat>;
    std::vector<std::pair<int, int>> rules;                    // which genre gives the rhythm in which part of the piece
    bool reshared = false;                                     // the same people with other shares
    int stopped = -2;                                          // the bar of the piece in which the band has just stopped
    float portion(int who) const;                              // the share among those who play
    int rapper() const;                                        // which of the genres has the word, or -1
    bool dances(int genre) const;                              // its drummer never leaves his pattern
    bool dancing() const;                                      // and he is the one whose beat these bars have
    static int unitOf(char letter, int bar);
    int ruleAt(size_t section, int at) const;
    void shareRhythm();
    bool drummerHas(int chan) const { return layout.drums >> chan & 1; }
    int sheet(const BarOut* const parts[3]) const;             // whose pattern the drummer plays in this bar
    void readSheet(std::vector<Heard>& all, const BarOut& from, bool machine) const;
    void halfTime(std::vector<Heard>& all) const;
    void calm(std::vector<Heard>& all, const Figure& figure) const;
    Figure figureOf(const std::vector<NoteOut>& notes, int first, int last) const;
    std::vector<NoteOut> lock(const std::vector<NoteOut>& own, const Figure& figure, const BarChords& chords, int most, int patch) const;
    void agree(std::vector<Heard>& all, const BarOut* const parts[3], const int patch[ChanCount], bool spoken);
    void thinWords();

    // ---- somebody who raps or sings (vocals.cpp)
    struct Turn {                                              // words that begin in this bar of the piece
        int bar = 0, bars = 0, who = 0;                        // for so many bars of the band; 0 its own performer, 1 the guest's
        int block = 0, half = 0;                               // all of a block (0) or one half of it (1, 2)
        float crowd = 0;
    };
    struct Vocal {
        int singer = -1, genre = -1;
        float stride = 1, shift = 0;                           // beats of the performer in one of the band's, semitones
        int version = 0;                                       // a song that comes back begins with other words
    };
    struct Span { float begin, in, out; };                     // of a turn, in beats of the recorded block
    Vocal vocal[2];                                            // the band's own performer and the one who came with the guest
    std::vector<Vocal> staying;                                // who performs already when somebody else comes or goes in the middle of a piece
    const Vocal* stayer(int genre) const { for (auto& v : staying) if (v.singer >= 0 && v.genre == genre) return &v; return nullptr; }
    std::vector<BarChords> chart;                              // what the band plays under a sung tune, by the bars of the piece
    std::vector<Turn> turns, echoes;                           // where somebody performs, and where the band plays the sung tune without him
    bool speaking = false;                                     // the turn of this bar is being performed
    bool joined = false;                                       // the visitor has come into the middle of this piece
    int microphone[2] = {-1, -1}, strip[2] = {-1, -1};         // who stands at the two microphones, and the genre they are set up for
    float met = 1;                                             // how far the band has moved its tempo towards a visitor
    // Bits of a seed: which piece of a listening it is and that these genres have just been chosen. The next ones stay the same
    // for a whole listening: where the round of line-ups began, and the pack that the choices of a score are dealt from.
    static constexpr uint64_t kDeals = 31, kAsked = 32, kRound = 15, kPack = 255;
    static constexpr int kRoundAt = 6, kPackAt = 10;
    static constexpr uint64_t kKept = kRound << kRoundAt | kPack << kPackAt;
    int card(int n, uint64_t salt) const;                      // one of n choices, dealt so that the next piece gets another one
    // The seed of a draw with odds. When it says the same as in the piece before, there is one more draw. That one may well
    // say the same again, so what a genre is known for still comes most often.
    template <class F> uint64_t another(uint64_t salt, F&& draw) const {
        const uint64_t pack = combine(pieceSeed >> kPackAt & kPack, salt);
        uint64_t seed = combine(pack, 0);
        for (uint64_t place = 1; place <= (pieceSeed & kDeals); ++place) {
            const uint64_t next = combine(pack, place * 2);
            seed = draw(next) == draw(seed) ? combine(pack, place * 2 + 1) : next;
        }
        return seed;
    }
    const Pattern& nextPattern(const std::vector<Pattern>& v, char letter, uint64_t salt, float target) const;
    bool chosen = false;                                       // since the last piece began
    int dealt = 0;                                             // how far the count of a listening is ahead of the pieces
    std::vector<std::pair<int, int>> sungLately;               // singers and the pieces in which they had their song
    std::vector<Said> heardLately;                             // and all words, since DealGeneration
    // A search for the seed of a piece: the pieces are dealt out by their shares, and of several seeds that bring the right
    // people the one is taken whose words were heard the longest ago.
    struct Search {
        int piece = -9; uint64_t before = 0; size_t heard = 0; bool chosen = false; Settings asked, wanted;     // what it was begun with
        Cast cast; bool alone = false, speaks = false;
        uint64_t mask = 0, bits = 0, drawn = 0, step = 0, half = 0;
        Pick pick;
    };
    static constexpr int kTries = 24, kEnough = 8;             // seeds to compare, and those that do when somebody cannot wait
    mutable Search searches[2];                                // for the piece that comes next and for the one that the radio plans
    Search searchFor(int piece, const Settings& s) const;
    Search& searching(int piece, const Settings& s) const;
    void look(Search& l, int tries) const;
    int placeFor(int genre, const Settings& s, int count, int piece) const;
    std::vector<int> deal(const std::vector<int>& all, uint64_t pack, int hand) const;
    bool singsWith(const Singer& who, int genre) const;          // a song for a band of this genre
    bool visits(const Singer& who, float stride, bool amid) const;             // a song for another band, now or when the piece begins
    int shiftTo(const Singer& who) const;                      // from where he recorded it to the key of the piece
    Vocal audition(int genre, bool visitor, bool amid = false) const;
    const Singer* tuneful() const;                             // the singer whose tune the whole piece is built on
    const Singer* songster() const;                            // the one who came with the guest
    int lost(const Turn& t, int block, int half) const;          // syllables that the next words would cut off
    void compSong();
    void spell(BarChords& chords, const Block& b, float from, float stride, int home, bool minor) const;
    void playTune(BarOut& o);
    void castSingers(float tempo = 0, bool amid = false);      // the tempo of a piece that has begun already, and whether the visitor comes only now
    float meets(float tempo) const;
    float agrees(float tempo, int rap, const Vocal* whose = nullptr) const;
    Vocal drawVoice(bool raps, int but, float lowest, float highest) const;
    std::vector<float> songsFor(int but) const;
    bool raps(int genre) const;
    Vocal anybody(int genre) const;
    void castVoices(float tempo, bool amid);
    int speakerAt(int at) const;
    float paced(float tempo) const;
    void planWords();
    void wordsAgain();                                         // after the guest or the shares have changed
    const Turn* turnIn(int at) const;
    const Block& blockOf(const Turn& t) const;
    Span spanOf(const Turn& t) const;
    int lengthOf(int who, const Block& b, bool half) const;    // in bars of the band
    bool performs(int who) const;
    bool loaded(int who) const;
    std::vector<char> spokenIn() const;                        // the sixteenths of this bar that belong to the words
    void makeRoom(std::vector<NoteOut>& notes, const std::vector<char>& taken, int patch, bool voices) const;
    void makeRoom(BarOut& o);
    bool sungAt(int step) const;
    void replySinger(BarOut& o);                               // what the band says between the lines (replies.cpp)
    int soloist(uint64_t seed, int avoid, std::string* bank) const;     // the instrument that has the tune when nobody sings it
    void microphones(BarOut& o);
    void words(BarOut& o);

    struct Lent { int piece = -1; size_t sec = 0; char letter = 'a'; };
    std::map<int, Lent> lent;                                 // the section of its own score a guest plays from
    char lentSection(int owner, void (*play)(Stage&));
    void interpret(BarOut& o);
    struct LastTouch { NoteOut note{}; int patch = -1; } lastTouch[ChanCount];
    const std::vector<Style>& book() const {
        return generation >= SceneGeneration ? mg::scenes() : generation >= GenreGeneration ? genres() :
               generation >= StyleGeneration ? idioms() : styles();
    }
    int recallMotif(Material& m, const Style& style, const Patch& patch, int first, int previous);
    void fitPhrase(std::vector<Mel>& notes, const Material& m, const Patch& patch, int start, int previous, int shift, bool cadence, int head);

    void drums(BarOut& o);
    void bass(BarOut& o);
    void chords(BarOut& o, Role role, int chan);
    void pad(BarOut& o);
    void lead(BarOut& o);
    void stab(BarOut& o);
    void effects(BarOut& o);
    float dynamics(MixState& mix) const;
    void stageLayers();
    void playTransition(BarOut& o);
    void arrangeBacking();
    void fitEnsemble(BarOut& o);
    void fitVoices(BarOut& o);
    bool playing(Role r) const;
    float warp(float beat) const;
    const Pattern& pickPattern(const std::vector<Pattern>& v, uint64_t seed, float dens) const;
    struct Ev { float pos, dur; char c; };
    std::vector<Ev> events(const Pattern& p, int bar, float stretch) const;
    std::vector<Ev> drumPhrase(const Style& style, const DrumLine& line, Role role, int level, bool mainLine, bool hasOpen) const;
    void personal(std::vector<Ev>& ev, Role role, char letter) const;   // every piece plays the patterns a little in its own way
    void note(BarOut& o, int chan, float beat, float dur, float key, float vel, float ms = 0);
    uint16_t keyMask(Mode m) const { return scaleMask(tonic, parentMode(m)); }

    uint64_t root;
    int newest;                                                 // the arranger of new pieces, an older one only in tests
    uint64_t forced = 0;
    int forcedKey = -1;
    int forcedMode = FullIntro, startMode = FullIntro;
    int forcedGeneration = CurrentGeneration, generation = CurrentGeneration;
    double forcedBpm = 0, startBpm = 0;
    float mood_[2]{0.5f, 0.5f};
    Settings want, have;
    std::vector<float> from, now, to;                           // style weights: before, current, target
    int morphLeft = 0, morphTotal = 1;
    bool wantSkip = false, started = false;
    int pieceNo = -1;
    uint64_t pieceSeed = 0;
    Session session;                                            // of this piece; empty in pieces from before the scores
    int key = 0, tonic = 0, prevKey = -1, metre = 4;            // the key of the piece and of the section that plays
    float beats = 4;
    std::string title;
    std::vector<Section> form;
    size_t sec = 0;
    int bar = 0, pieceBar = 0, pieceBars = 0;
    std::map<char, Material> mats;
    std::vector<MotifNote> motif;                             // one rhythmic shape, measured in scale steps from its first note
    Spec spec;
    double bpm = 0;
    Slot slots[ChanCount];
    std::vector<int> lastVoicing[ChanCount];
    int lastBass = 36, lastCounter = 62;
    Chord held{}; int heldBars = 0;
    float intensity = 0.5f;
    float introAt[RoleCount]{}, outroAt[RoleCount]{};
    float layer[RoleCount]{};
    bool ringing = false;
    float sounding = 0;                                         // beats into the next bar that something still rings
};

std::string makeTitle(uint64_t seed, float valence, float energy, bool english = false);

}  // namespace mg
