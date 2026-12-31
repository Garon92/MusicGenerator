// Musical styles, read once from the text in data/styles.inc.
#pragma once
#include "patches.h"
#include "theory.h"

namespace mg {

enum Trait : int { Energy, Dance, Acoustic, Harmony, Melody, Density, Valence, Improv, TraitCount };
enum MixPar : int { MRev, MDec, MDly, MSide, MKick, MBass, MBright, MWide, MGlue, MDrive, MixCount };
enum Role : int { RKick, RSnare, RHats, RPerc, RBass, RComp, RComp2, RPad, RArp, RLead, RStab, RTex, RHarm, RForm, RoleCount };
enum class Fill { None, Soft, Edm, Break, Trap, Tom, Drum, Reggae, Rock, Jazz, Latin, Film };
// How strongly a score needs its original drummer, bass and tempo when mixed.
enum class Pulse { Flexible, Band, Beat, Tight, Club, Breaks, Industrial };
enum class LeadKind { Hook, Head, Riff, Solo, Drift, Tune, Theme, Sequence };

struct Step { float pos; char c; float len; };          // beats, in straight time; len of one step
struct Bar { std::vector<Step> steps; float beats = 4; };
struct Pattern { int metre = 4; std::vector<Bar> bars; std::string raw; int notes() const; };
Pattern genrePattern(const std::string& raw);
struct DrumLine { int key; bool perc; Pattern pat; };
struct Groove { int level = 1; std::vector<DrumLine> lines; };
struct PatchWeight { int patch; float w; };
struct Part { std::vector<PatchWeight> patches; std::vector<Pattern> pats; bool empty() const { return patches.empty(); } };
struct Progression { Mode mode = Ionian; char section = 0; std::vector<std::vector<Chord>> bars; };
struct Kit { std::string id; float w; };
using SongForm = std::vector<std::pair<char, int>>;

struct Style {
    std::string id, name, family;
    Pulse pulse = Pulse::Flexible;
    bool club() const { return pulse == Pulse::Club || pulse == Pulse::Breaks || pulse == Pulse::Industrial; }
    bool beat() const { return club() || pulse == Pulse::Beat || pulse == Pulse::Tight; }
    bool tight() const { return pulse == Pulse::Tight || pulse == Pulse::Club || pulse == Pulse::Breaks; }
    float bpm = 120, bpmLo = 100, bpmHi = 140, s8 = 0, s16 = 0, hum = 0.2f, lay = 0;
    float traits[TraitCount]{0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.4f};
    float mix[MixCount]{0.4f, 1.6f, 0.2f, 0, 1, 1, 0.5f, 0.6f, 0.4f, 0};
    float sig[RoleCount]{0.5f, 0.45f, 0.45f, 0.4f, 0.55f, 0.55f, 0.35f, 0.4f, 0.35f, 0.5f, 0.35f, 0.3f, 0.5f, 0.4f};
    std::vector<Kit> kits;
    std::string percKit = "perc";
    std::vector<Groove> grooves, percs;
    std::vector<Pattern> kickPhrases, hatPhrases, rimPhrases, peakHats;
    Part part[RoleCount];
    std::vector<Pattern> cells;
    LeadKind kind = LeadKind::Hook;
    float dens = 0.45f, leap = 0.35f, orn = 0.3f;
    float vinyl = 0, air = 0, crash = 0.6f, rise = 0.2f, acid = 0, wob = 0, hroll = 0, antic = 0, harm = 0, timp = 0, rubato = 0;
    Fill fill = Fill::Drum;
    std::vector<Progression> progs;
    SongForm form;
    std::vector<SongForm> alternatives;
    SongForm arrange(uint64_t seed, float variety, float barsPerMinute) const;
    std::vector<std::pair<int, float>> metres;
    // Written out bar by bar in scenes.cpp. The faders (dB, one per mixer
    // channel), its low and high shelf and the tone of the whole (low shelf,
    // presence, air, width) belong to that score.
    bool scene = false;
    std::vector<PatchWeight> reply;        // who takes the second voice
    // Players who sit in for a whole piece. Each was auditioned on its own against released recordings of the genre.
    struct Swap { int from, to; float w; };
    std::vector<PatchWeight> guests[RoleCount];
    std::vector<Kit> spareKits;
    std::vector<Swap> swaps;               // a soloist who owns another instrument of the same kind and plays the whole piece on it
    // dB that bring everybody who may take a seat to one loudness, so that the balance of the band survives a change of players.
    struct Level { int chan; std::string who; float db; };
    std::vector<Level> levels;
    // How much more or less often than written a player, a kit or a mode is drawn. Learned from many measured songs of the genre.
    struct Worth { std::string who; float factor; };
    std::vector<Worth> worth;
    float worthOf(std::string_view who) const {
        for (auto& x : worth) if (x.who == who) return x.factor;
        return 1;
    }
    float levelOf(int chan, std::string_view who) const {
        for (auto& x : levels) if (x.chan == chan && x.who == who) return x.db;
        return 0;
    }
    float fader[18]{}, weight[18]{}, shine[18]{}, tone[6]{};
    float seat[18]{};                 // dB, a part that sits closer than its kind usually does: reeds with the tune, a second soloist
    float tape = 0, old = 0;          // wow and flutter of a worn tape; one microphone and a narrow band, 0 to 1
    float press[3]{};                 // lows, middle and top squeezed towards their average like on a loud record; below 0 they open up
    float around = 0;                 // how much of one shared room is heard, 0 to 1
    float loop = 0;                   // how much the band sounds like a loop cut from an old record, 0 to 1
    float level = 0;                  // dB, measured: what brings the full band to the loudness of all the others
    float loud = 0;                   // dB on top of that: records of this genre are that loud
    float sides[2]{};                 // dB on the sides of the middle and of the top, so that the record is as wide as others of its kind
    float ring = 0;                   // how loud a bright room around the top rings on, 1 = as loud as the top itself
    float body = .6f, lively = 0;     // how strongly the left hand fills the octave above the bass, and how often a chord is regrouped or a voice inside it moves
    float silk = -9;                  // dB, how near to the loudness of a voice its s may come
    float drop = 0, under = 0;        // how much deeper the kick is tuned (semitones), and how loud an octave below a high bass is
    float hold = 0, soft = 0;         // how far a bass note rings towards the next one (1 = all the way), and how softly it begins (s)
    float overheads = 420;            // Hz, where the microphones above a recorded kit are cut in a written arrangement
    bool has(Role r) const;
};

const std::vector<Style>& styles();
int styleIndex(std::string_view id);
const std::vector<std::string>& styleErrors();           // empty unless the data has a mistake
const std::vector<Progression>& commonProgressions();    // for moods and scales a style does not know itself

}  // namespace mg

namespace mg {
const std::vector<Pattern>& metreCells(int metre);       // melody rhythms for 3/4 and 6/8
}
