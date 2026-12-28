// Play the written strokes after swing and the shared movement of the band.
#include "players.h"

namespace mg {
namespace {
using Line = std::vector<NoteOut*>;

bool live(const Player& p) { return p.bank.starts_with("kit_"); }

const NoteOut* alongside(const Line& line, float beat) {
    for (auto* n : line) {
        if (n->beat > beat + 0.001f) break;
        if (std::fabs(n->beat - beat) < 0.001f) return n;
    }
    return nullptr;
}

void stroke(NoteOut& n, float strength, float ms) {
    n.vel = std::min(1.f, n.vel * strength);
    n.ms += ms;
}

// Lean into the pulse in compound time. The eighth at the end of 7/8
// belongs to the last group of three, not a fourth quarter note.
bool pulse(const Performance& m, float beat) {
    if (m.info.metre == 6) return beat < 0.01f || std::fabs(beat - (1.5f + m.spec.s8 / 6)) < 0.01f;
    if (m.info.metre == 7 && beat > 2.01f) return false;
    return std::fabs(beat - std::round(beat)) < 0.01f;
}

void pedals(Performance& m) {
    auto& foot = m.part[CKick];
    if (!live(foot)) return;
    const NoteOut* prev = foot.previous;
    for (auto* n : foot.notes) {
        // Second stroke of a quick double. Keep a strong landing on the
        // next beat and leave the feathered quarter notes in jazz alone.
        if (prev && (n->beat - prev->beat) * m.beatMs < 175 && !pulse(m, n->beat) && n->vel < 0.85f) {
            stroke(*n, 0.91f, 1.8f);
        } else if (n->beat == 0 && n->vel > 0.55f && m.info.bar % 4 == 0) {
            stroke(*n, 1.045f, 0);
        }
        prev = n;
    }
}

void cymbals(Performance& m) {
    auto& hats = m.part[CHats];
    if (!live(hats)) return;
    const NoteOut* prev = hats.previous;
    for (size_t i = 0; i < hats.notes.size(); ++i) {
        auto& n = *hats.notes[i];
        if (n.key == 39 && hats.bank == "kit_brush") {
            // Voice doubles the gate of a sweep. Reach the next sweep,
            // including the shortened skips in swing time.
            float end = m.beats;
            for (size_t j = i + 1; j < hats.notes.size(); ++j)
                if (hats.notes[j]->key == 39) { end = hats.notes[j]->beat; break; }
            n.dur = clampf((end - n.beat) * 0.51f, 0.09f, 0.54f);
            n.swell = -0.22f;
            continue;
        }
        if (n.key == 44) { // the left foot closes the open hat
            if (prev && (prev->key == 46 || prev->key == 47)) stroke(n, 1.06f, -2);
            continue;
        }
        bool ride = n.key == 51 || n.key == 53 || n.key == 59;
        bool on = pulse(m, n.beat);
        bool skip = prev && n.beat - prev->beat < 0.76f && n.beat > prev->beat;
        if (ride && hats.style == "swing") {
            bool twoFour = on && m.info.metre == 4 && (int)n.beat % 2;
            stroke(n, twoFour ? 1.075f : on ? 1.f : 0.87f, on ? -1.f : 2.f);
        } else if (n.key == 46 || n.key == 47) {
            // Open with a little lift into the end of a phrase.
            if (m.info.bar % 4 == 3 && n.beat > m.beats - 0.8f) stroke(n, 1.08f, -2);
        } else if (on) {
            stroke(n, m.peak ? 1.055f : 1.035f, -1.5f);
        } else if (skip && n.vel < 0.8f) {
            // Lift the wrist for the return. Written offbeat accents win.
            bool fast = n.beat - prev->beat < 0.36f;
            stroke(n, fast ? 0.85f : 0.93f, fast ? 2.5f : 1.5f);
        }
        if (m.spec.produced && (n.key == 42 || ride)) {
            // Let the foot and stick speak on two and four. The tip
            // skims back across the cymbal between the accents.
            float speed = clamp01((500.f - m.beatMs) / 180.f);
            if (n.key == 42) {
                n.dur = std::min(n.dur, (on ? 145.f : 90.f) / m.beatMs);
                n.swell = on ? -0.29f : -0.55f;
            } else n.swell = -0.18f - speed * 0.26f;
            if (skip && !on && n.vel < 0.78f) stroke(n, 1.f - speed * 0.11f, speed);
            if (ride && hats.style == "swing" && on && m.info.metre == 4) {
                bool lift = (m.info.bar % 2 ? 3 : 1) == (int)n.beat;
                if (!lift) stroke(n, 0.92f, 0.8f);
            }
        }
        prev = &n;
    }
}

// Choose the heavier backbeat once per bar. Leave a little more room for
// the lead's entrance and answer with the stick at the end of the line.
void snareTouch(const Performance& m, NoteOut& n, bool left, bool fill, float after) {
    const auto& snare = m.part[CSnare];
    // In double-time punk the snare falls between every pair of kicks.
    bool fast = snare.style == "punk" && std::fabs(n.beat - std::floor(n.beat) - 0.5f) < 0.08f;
    bool pair = m.info.metre == 4 && (fast || n.beat == 1 || n.beat == 3);
    bool answer = m.ending || m.info.bar % 4 == 3;
    Rng bar(combine(m.info.seed, 0x736e00 + m.info.pieceBar));
    bool late = answer || bar.chance(m.info.bar % 2 ? 0.75f : 0.38f);
    bool accent = fast ? ((int)n.beat % 2 == late) : (n.beat == 3) == late;
    Rng hand(combine(bar.s, (int)std::lround(96 * n.beat)));
    if (pair && n.vel > 0.53f && !fill) {
        float weight = fast ? (accent ? 0.96f : 0.83f) : (accent ? 1.f : 0.88f);
        if (!accent && alongside(m.part[CLead].notes, n.beat)) weight *= 0.96f;
        stroke(n, weight, accent ? -1.4f : 1.1f);
        // A rimshot catches both head and hoop. A brush dig is a
        // different gesture, so leave that kit's written strokes alone.
        if (accent && (!fast || n.beat > 2) && n.key == 38 && snare.bank != "kit_brush" &&
            n.vel > 0.71f && (answer || (m.peak && hand.chance(0.35f)))) n.key = 40;
    }
    // Keep a soft stroke audible against the hi-hat and bass. The
    // response of the wires should outlast the initial stick noise.
    bool funk = snare.style == "funk" || snare.style == "fusion";
    bool ghost = funk && !fill && n.key == 38 && n.vel < 0.44f;
    if (ghost) stroke(n, after < 0.33f ? 1.33f : 1.15f, after < 0.33f ? -3.f : 1.f);
    float touch = hand.range(-0.04f, 0.04f);
    stroke(n, 1.f + touch, (left ? 0.55f : -0.55f) - touch * 28.f);

    // The rebound damps the wires before another stroke. A quiet tap
    // has little sustain, while an isolated accent can ring out.
    float force = clamp01((n.vel - 0.28f) / 0.65f);
    float ring = ghost ? 144.f : lerp(105.f, 365.f, force);
    float space = std::min(after * 0.86f, fast ? 0.52f : 0.68f) * m.beatMs;
    float length = clampf(space, 90.f, ring);
    n.dur = length / m.beatMs;
    n.swell = ghost ? -0.39f : lerp(-0.68f, -0.24f, force * length / ring);
}

// Snare and toms share a pair of sticks. Keep the left hand available
// for quiet taps under the ride, then alternate through a run around the kit.
void sticking(Performance& m) {
    auto& snare = m.part[CSnare];
    auto& cym = m.part[CCym];
    Line heads;
    if (live(snare)) heads = snare.notes;
    if (live(cym)) for (auto* n : cym.notes) {
        if (n->key == 49 || n->key == 57) {
            // Bring the crash down with the kick, slightly behind the foot.
            if (auto* kick = alongside(m.part[CKick].notes, n->beat))
                stroke(*n, m.peak ? 1.06f : 1.f, clampf(kick->ms + 2 - n->ms, -5, 5));
        } else heads.push_back(n);
    }
    std::stable_sort(heads.begin(), heads.end(), [](auto a, auto b) { return a->beat < b->beat; });

    const NoteOut* prev = live(snare) ? snare.previous : nullptr;
    bool left = true;
    for (size_t i = 0; i < heads.size(); ++i) {
        auto& n = *heads[i];
        const NoteOut* next = i + 1 < heads.size() ? heads[i + 1] : nullptr;
        float before = prev ? n.beat - prev->beat : 10.f;
        float after = next ? next->beat - n.beat : 10.f;
        bool close = before < 0.39f && before * m.beatMs < 240;
        bool run = close || (after < 0.39f && after * m.beatMs < 240);
        bool fill = (m.ending || m.info.bar % 8 == 7) && n.beat >= m.beats - 2 && run;
        // A single grace note into the last backbeat still resolves on
        // the accent. Only a continuing run takes the sticks into a fill.
        if (m.spec.produced && close && prev->vel < 0.49f && after > 0.55f && n.key == 38)
            fill = false;
        auto& hats = m.part[CHats];
        auto* hat = live(hats) ? alongside(hats.notes, n.beat) : nullptr;
        bool occupied = hat && hat->key != 44;
        left = occupied || (close ? !left : !run);
        bool pickup = next && after <= 0.55f && next->vel > 0.6f;
        bool echo = prev && before <= 0.55f && prev->vel > 0.6f;
        if (n.key == 38 && n.vel < 0.49f && (pickup || echo)) {
            // A low tap on the way up to an accent, or a stick bouncing
            // back from it. Let the tap approach its own parent stroke.
            stroke(n, pickup ? 0.84f : 0.76f, pickup ? 3.f : -3.f);
        } else if (n.key == 38 && n.vel > 0.6f && pulse(m, n.beat) && !fill &&
                   (!run || (prev && close && prev->vel < 0.49f) || (next && after < 0.39f && next->vel < 0.49f))) {
            // Keep the existing style's backbeat placement (spec.lay).
            // A ghost note next to it must not turn it into a light tap.
            stroke(n, 1.055f, snare.bank == "kit_rock" ? 1.8f : 0);
        } else if (run) {
            bool move = close && prev->key != n.key;
            float amount = left ? 0.94f : 1.025f;
            if (move) amount *= 1.05f;
            if (fill) amount *= lerp(0.94f, 1.10f, (n.beat + 2 - m.beats) * 0.5f);
            stroke(n, amount, (left ? 1.5f : -1.f) + (move ? 2.f : 0.f));
        }
        if (m.spec.produced && n.ch / 2 == CSnare && (n.key == 38 || n.key == 40))
            snareTouch(m, n, left, fill, after);
        prev = &n;
    }
}

// The treble drum is tuned once per piece. On the bass drum the varying
// pressure of the left hand is already present in the recorded strokes.
void tabla(Performance& m) {
    NoteOut* ringing[2]{};
    for (auto* note : m.part[CPerc].notes) {
        int k = (int)note->key;
        if (k < 90 || k > 117) continue;
        bool bass = k <= 92, muted = k == 92 || k == 93;
        auto& last = ringing[(int)bass];
        note->pan = bass ? -.41f : -.12f;
        note->dur = (muted ? 68.f : bass ? 560.f : 440.f) / m.beatMs;
        stroke(*note, muted ? .86f : k == 91 ? 1.04f : 1.f, bass ? -3.f : 1.f);
        if (last) {
            // Landing a hand cuts its previous resonance, leaving the
            // other hand's drum free to ring on a combined stroke.
            float span = note->beat - last->beat;
            last->dur = std::min(last->dur, std::max(.03f, span - 19.f / m.beatMs));
            if (span * m.beatMs < 180.f) note->vel *= .91f;
        }
        last = note;
    }
}

void percussion(Performance& m) {
    const auto& player = m.part[CPerc];
    if (player.bank == "perc" && (player.style == "filmi" || player.style == "hindustaniclassical"))
        tabla(m);
    bool acoustic = false, programmed = false;
    for (int c : {CKick, CSnare, CHats}) {
        acoustic |= live(m.part[c]);
        programmed |= m.part[c].bank.starts_with("syn:");
    }
    if (player.bank == "perc" && (!programmed || acoustic)) {
        // Congas and bongos have separate players. Leave the clave and
        // isolated bell strokes in place. A returning shaker stroke is
        // lighter, unless the part explicitly accents the offbeat.
        const NoteOut* bell = nullptr;
        const NoteOut* last[6]{};
        bool returning[6]{};
        for (auto* n : player.notes) {
            int k = (int)n->key;
            if (m.spec.produced && player.style == "afrobeat" && (k == 67 || k == 68)) {
                // The wrist travels between the two mouths of the bell.
                // Let the first high note after each low one speak, then
                // damp the bounce before returning to the low bell.
                const bool low = k == 68;
                bool bounce = !low && bell && bell->key == 67;
                stroke(*n, bounce ? 0.78f : low ? 1.f : 1.09f, bounce ? 4 : low ? -2 : -5);
                n->dur = std::min(n->dur, (bounce ? 72.f : low ? 207.f : 129.f) / m.beatMs);
                n->swell = bounce ? -0.55f : -0.18f;
                bell = n;
            }
            if (m.spec.produced && player.style == "salsa" && k == 63) {
                // The heel of the hand closes the skin. The following
                // fingertips stay light, especially just before a slap.
                bool heel = pulse(m, n->beat);
                stroke(*n, heel ? 0.86f : 0.73f, heel ? -2 : 4);
                n->dur = std::min(n->dur, (heel ? 108.f : 71.f) / m.beatMs);
                n->swell = heel ? -0.36f : -0.61f;
            }
            int group = k == 54 ? 0 : k == 69 ? 1 : k == 70 ? 2 : k == 71 ? 3 :
                        k == 60 || k == 61 ? 4 : k >= 62 && k <= 64 ? 5 : -1;
            if (group < 0) continue;
            const NoteOut* p = last[group];
            bool pair = p && n->beat > p->beat && (n->beat - p->beat) * m.beatMs < 320;
            returning[group] = pair && !returning[group];
            if (group < 4) {
                if (returning[group] && n->vel < p->vel + 0.05f) {
                    stroke(*n, 0.92f, 2.5f);
                    n->dur = std::min(n->dur, 0.2f);
                }
            } else if (pair) {
                bool open = k == 64 || k == 61;
                stroke(*n, open ? 1.05f : returning[group] ? 0.92f : 1.f, open ? 2.f : -1.f);
                if (!open) n->dur = std::min(n->dur, 0.21f);
            }
            last[group] = n;
        }
    }

    // Alternate mallets through the written timpani crescendo.
    const NoteOut* prev = nullptr;
    bool left = false;
    for (auto* n : m.part[CTimp].notes) {
        bool roll = prev && prev->key == n->key && n->beat - prev->beat < 0.37f;
        left = roll && !left;
        if (roll) stroke(*n, left ? 0.96f : 1.025f, left ? 1.5f : -1.f);
        prev = n;
    }
}
} // namespace

void playDrums(Performance& m) {
    pedals(m);
    cymbals(m);
    sticking(m);
    percussion(m);
}
} // namespace mg
