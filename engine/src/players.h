// Final interpretation of a bar. Notes are grouped by instrument and
// sorted by written beat, then pitch. Keep their score positions intact.
#pragma once
#include "compose.h"

namespace mg {

struct Player {
    std::vector<NoteOut*> notes;
    const Patch* patch = nullptr;
    std::string_view style, bank;
    const NoteOut* previous = nullptr; // last note, beat relative to this bar (negative)
};

struct Performance {
    Player part[ChanCount];
    const Info& info;
    float beats, beatMs;
    bool peak, ending; // chorus/drop, last bar of section
    const Spec& spec;
    int pulse = -1;    // set by the band somebody visits: 0 a drummer, 1 a machine, 2 nobody keeps the time
};

// Keep drum machines, sequenced basses, arps and effects on their
// programmed clock. A keyboard solo can still phrase over that clock.
inline bool played(const Patch& p, std::string_view bank, int ch) {
    std::string_view name = p.id;
    return (p.kind == Kind::Sample && !bank.starts_with("syn:")) || p.kind == Kind::Organ ||
           std::string_view(p.fam) == "keys" || name == "voice_ooh" || name == "choir" ||
           (ch == CLead && name.starts_with("lead_") && name != "lead_chip");
}

void playDrums(Performance& music);
void playStrings(Performance& music); // picked and plucked
void playBows(Performance& music);    // bowed and blown
void playKeys(Performance& music);
} // namespace mg
