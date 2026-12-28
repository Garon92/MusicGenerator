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
