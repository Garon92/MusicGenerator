// Performance of the written bar, after swing and the section's dynamics.
// Listen to the other players' actual attacks before choosing an accent.
#include "compose.h"

namespace mg {
namespace {
using Line = std::vector<NoteOut*>;

bool together(float a, float b) { return std::fabs(a - b) < 0.001f; }
const NoteOut* strike(const Line& line, float at, float minimum) {
    for (auto* n : line) if (together(n->beat, at) && n->vel >= minimum) return n;
    return nullptr;
}

// Assign the written pitches to distinct strings, lowest first. Four frets
// under the hand, plus open strings. Prefer the original register, then an
// octave displacement, then leaving out one of the doubled notes.
void grip(NoteOut** chord, int count, const Patch& patch) {
    const int open[] = {patch.lo == 38 ? 38 : 40, 45, 50, 55, 59, 64};
    std::array<int, 6> current{}, best{};
    int cost = 10000;
    auto place = [&](auto& recurse, int i, int string, int low, int high, int pitch, int paid) -> void {
        if (paid >= cost) return;
        if (i == count) { best = current; cost = paid; return; }
        const int written = (int)chord[i]->key;
        for (int k : {written, written - 12, written + 12}) {
            if (k <= pitch || k < patch.lo || k > patch.hi) continue;
            for (int s = string; s < 6; ++s) {
                int fret = k - open[s];
                if (fret < 0) break;
                if (fret > 15) continue;
                int a = fret ? std::min(low, fret) : low, b = std::max(high, fret);
                if (b - a > 3) continue;
                current[i] = k;
                recurse(recurse, i + 1, s + 1, a, b, k, paid + (k != written ? 8 : 0));
            }
        }
        bool doubled = false;
        for (int j = 0; j < count; ++j)
            if (i != j && mod(written - (int)chord[j]->key, 12) == 0) doubled = true;
        current[i] = 0;
        recurse(recurse, i + 1, string, low, high, pitch, paid + (i == 0 ? 55 : doubled ? 20 : 32));
    };
    place(place, 0, 0, 16, 0, 0, 0);
    for (int i = 0; i < count; ++i) {
        if (best[i]) chord[i]->key = (float)best[i];
        else chord[i]->vel = 0;
    }
}

void guitar(Line& notes, const Patch& patch, bool peak, bool sixteenths) {
    const bool driven = patch.amp > 0;
    for (size_t i = 0; i < notes.size();) {
        float at = notes[i]->beat;
        size_t end = i + 1;
        while (end < notes.size() && together(notes[end]->beat, at)) ++end;
        int count = (int)(end - i);
        if (count < 2 || count > 6) { i = end; continue; }

        NoteOut** chord = notes.data() + i;
        float start = chord[0]->ms;
        for (int j = 1; j < count; ++j) start = std::min(start, chord[j]->ms);
        std::sort(chord, chord + count, [](auto a, auto b) { return a->key < b->key; });
        grip(chord, count, patch);
        // Strum in alternation. Upstrokes catch the lighter strings first.
        // On amplified guitars palm-mute the short strokes between accents.
        float sub = std::fmod(at * (sixteenths ? 2 : 1), 1.f);
        bool up = sub >= 0.4f;
        bool shortStroke = chord[0]->dur < 0.55f;
        float spacing = sixteenths || driven ? 4.f : up ? 7.f : 10.f;
        int order = 0;
        for (int j = 0; j < count; ++j) {
            auto& n = *chord[up ? count - 1 - j : j];
            if (!n.vel) continue;
            n.ms = start + spacing * order++;
            if (up && j >= 2) n.vel *= 0.83f;
            if (sixteenths && shortStroke) n.dur = std::min(n.dur, 0.17f);
            if (driven && shortStroke && !peak && std::fmod(at, 1.f) > 0.01f) {
                n.mute = std::max(n.mute, 0.52f);
                n.dur *= 0.78f;
            }
        }
        i = end;
    }
}

// One real drummer can use both pedals while playing the snare and a
// cymbal. Let a crash or a tom replace the sticking on the ride/hi-hat.
// Hand percussion and programmed layers can have their own players.
void drumHands(Line& hands) {
    auto priority = [](const NoteOut& n) {
        if (n.ch / 2 == CSnare) return 3.f + n.vel;
        if (n.ch / 2 == CCym) return 2.f + n.vel;
        return n.vel;
    };
    std::stable_sort(hands.begin(), hands.end(), [&](auto a, auto b) {
        if (a->beat != b->beat) return a->beat < b->beat;
        return priority(*a) > priority(*b);
    });
    float at = -1;
    int hits = 0;
    for (auto* n : hands) {
        if (!together(at, n->beat)) { at = n->beat; hits = 0; }
        if (++hits > 2) n->vel = 0;
    }
}

// Let a syncopated kick catch a nearby bass note. Only move a short,
// interior chord tone by one subdivision. Leave walking lines, clave,
// anticipations, downbeats and the written approach to the next bar alone.
void lockBass(const Line& kick, const Line& bass, float beats, const Chord& chord) {
    for (auto* k : kick) {
        const float at = k->beat;
        if (k->vel < 0.53f || at < 0.4f || at > beats - 0.45f || strike(bass, at, 0)) continue;
        for (size_t i = 1; i + 1 < bass.size(); ++i) {
            NoteOut& n = *bass[i];
            NoteOut& prev = *bass[i - 1];
            float next = bass[i + 1]->beat;
            if (!chord.has((int)n.key) || std::fabs(n.beat - at) > 0.34f || n.dur > 0.55f || n.vel < 0.43f ||
                std::fmod(n.beat, 1.f) < 0.01f || strike(kick, n.beat, 0.45f) ||
                at - prev.beat < 0.16f || next - at < 0.16f) continue;
            prev.dur = std::min(prev.dur, (at - prev.beat) * 0.93f);
            n.beat = at;
            n.dur = std::min(n.dur, (next - at) * 0.93f);
            break;
        }
    }
}

} // namespace

void Composer::perform(BarOut& o) {
    const auto& section = form[sec];
    const bool peak = section.peak >= 0;
    const bool answer = bar % 4 >= 2;
    const bool breath = bar % 4 == 3 && section.letter != 'e';
    auto style = [&](Role r) -> const Style& { return book()[spec.src[r] >= 0 ? spec.src[r] : spec.lead]; };
    const auto& low = style(RBass);
    const auto& backing = style(RComp);
    const bool funk = low.id == "funk" || low.id == "neosoul" || low.id == "fusion" || low.id == "soul";
    const bool rock = low.id == "rock" || low.id == "indie" || low.id == "punk" || low.id == "metal";
    const bool backbeat = funk || rock || low.id == "pop" || low.id == "hiphop" || low.id == "lofi" || low.id == "downtempo";
    const bool chopping = backing.id == "funk" || backing.id == "afrobeat" || backing.id == "disco";

    Line lines[ChanCount], hands;
    for (auto& n : o.notes) {
        const int ch = n.ch / 2;
        lines[ch].push_back(&n);
        if (ch >= CSnare && ch <= CCym && n.key != 44 && slots[ch].bank.starts_with("kit_")) hands.push_back(&n);
    }
    drumHands(hands);
    const auto& kick = lines[CKick];
    const auto& bass = lines[CBass];
    const auto& lead = lines[CLead];
    const auto& chords = chordsAt(bar);
    if (backbeat && !spec.pianoPop && metre == 4 && chords.size() == 1 && have.rhythm != Steady) {
        lockBass(kick, bass, beats, chords.front().second);
    }

    // Let a picked bass ring under the longer guitar strokes. Retain the
    // gaps of the clipped notes and never lengthen a passing tone.
    if (rock && chords.size() == 1) for (size_t i = 0; i + 1 < bass.size(); ++i) {
        NoteOut& n = *bass[i];
        if (n.vel < 0.45f || n.dur >= 0.3f || !chords.front().second.has((int)n.key)) continue;
        const float gap = bass[i + 1]->beat - n.beat;
        if (gap >= 0.48f && strike(lines[CComp], n.beat, 0.5f))
            n.dur = std::min(gap * 0.82f, n.dur * 1.7f);
    }

    // End a funk answer together, leaving just the drummer's pickup. Rock
    // saves this break for a longer fill leading back into the chorus.
    // Keep a written anticipation or an offbeat part from a guest intact.
    if (((funk && bar % 8 == 3) || (rock && bar % 8 == 7)) && metre == 4 && !kick.empty() &&
        !bass.empty() && chords.size() == 1 && std::strchr("abs", section.letter) &&
        spec.src[RComp] == spec.src[RBass] && spec.src[RKick] == spec.src[RBass]) {
        float stop = warp(funk ? 3.25f : 3.5f);
        for (int c : {CKick, CBass, CComp, CComp2, CArp}) for (auto* n : lines[c]) {
            if (n->beat >= stop - 0.01f) n->vel = 0;
            else n->dur = std::min(n->dur, stop - n->beat);
        }
    }

    // Accents rather than wholesale doubling. A short guitar or keyboard
    // stroke can fill the gap after a bass hit. The quieter hats keep time.
    for (auto& n : o.notes) {
        const int ch = n.ch / 2;
        if (ch == CKick && strike(bass, n.beat, 0.45f)) n.vel *= 1.05f;
        if (ch == CBass && n.vel > 0.42f) {
            if (auto* k = strike(kick, n.beat, 0.5f)) {
                n.vel *= backbeat ? 1.11f : 1.04f;
                n.ms = lerp(n.ms, k->ms + spec.lay * 0.35f, 0.7f);
            } else if (funk) n.vel *= 0.94f;
        }
        if (ch == CHats) {
            bool accent = strike(kick, n.beat, 0.5f) || strike(lines[CSnare], n.beat, 0.48f);
            if (accent && n.key != 44) n.vel *= 0.89f;
        }
        if ((ch == CComp || ch == CComp2 || ch == CStab) && !spec.pianoShare && !n.mute) {
            bool withBass = strike(bass, n.beat, 0.45f);
            if (rock && withBass && strike(kick, n.beat, 0.5f)) n.vel *= 1.09f;
            if (chopping) n.vel *= withBass ? 0.92f : 1.07f;
            if (answer && (ch == CComp2 || ch == CStab)) {
                bool room = std::none_of(lead.begin(), lead.end(), [&](auto* l) {
                    return n.beat >= l->beat - 0.05f && n.beat < l->beat + std::min(l->dur, 0.65f);
                });
                n.vel *= room ? 1.07f : 0.80f;
            }
        }
        n.vel = std::min(1.f, n.vel);
    }

    for (int ch = CBass; ch <= CStab; ++ch) {
        auto& line = lines[ch];
        if (line.empty() || slots[ch].planned < 0) continue;
        const Patch& p = patches()[slots[ch].planned];
        std::string_view family = p.fam, id = p.id;
        if (family == "guitar" && p.strum && (ch == CComp || ch == CComp2))
            guitar(line, p, peak, chopping);
        if (ch == CLead && family == "guitar" && p.mono) {
            // Bend into a target from the preceding fret. A rest, repeated
            // pitch or wide leap gets a clean attack with the pick.
            const NoteOut* previous = nullptr;
            for (auto* n : line) {
                float step = previous ? n->key - previous->key : 0;
                bool linked = previous && n->beat - previous->beat - previous->dur < 0.18f;
                bool bend = linked && step >= 1 && step <= 2 && n->dur >= 0.6f &&
                            (n->slide || (answer && n->dur > 1.2f));
                n->slide = bend ? -step : 0;
                if (bend) n->slideTime = 0.14f;
                previous = n;
            }
        }

        // A wind player's tongue separates short notes, a long note
        // tapers before a breath. Leave room even in an improvised solo.
        bool wind = family == "wind" || family == "sax" || family == "brass" || id == "harmonica";
        if (wind) for (auto* n : line) {
            n->slide *= family == "sax" ? 0.42f : 0.17f;
            if (n->dur < 0.48f) n->dur *= ch == CStab ? 0.67f : 0.86f;
            if (breath && ch == CLead && n->beat + n->dur > beats - 0.42f) {
                float gap = clampf((float)o.bpm * 0.0025f, 0.22f, 0.48f);
                n->dur = std::min(n->dur, std::max(n->dur * 0.46f, beats - gap - n->beat));
                n->swell = -0.5f;
                n->vel *= 0.92f;
            } else if (!n->swell && n->dur > 1.f) n->swell = answer ? -0.25f : 0.19f;
        }

        // Separate short bow strokes from long, swelling lines. Pizzicato
        // retains the decay of the recorded string.
        if (family == "strings" && p.kind == Kind::Sample && id != "strings_pizz") for (auto* n : line) {
            n->slide *= 0.25f;
            if (id == "strings_spic") n->dur = std::min(n->dur, 0.38f);
            else if (!n->swell && n->dur >= 0.85f) n->swell = breath ? -0.34f : 0.28f;
        }

        // These are the backing channels whose filters reset on entry
        // in effects(). Leave the build, breakdown and wobble intact.
        if (ch <= CArp && p.kind == Kind::Analog && p.cut > 0 && id != "bass_wobble" &&
            !std::strchr("iku", section.letter)) {
            float target = 0.58f + 0.56f * intensity + (bar % 4 == 2 ? 0.09f : breath ? -0.08f : 0.f);
            o.autos.push_back({0, ch, AutoKind::Cut, target, beats * (peak ? 0.35f : 0.8f)});
        }
    }
    std::erase_if(o.notes, [](const NoteOut& n) { return n.vel <= 0; });
}

} // namespace mg
