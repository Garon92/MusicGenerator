// Breath, bow direction and pressure on the already timed part.
#include "players.h"

namespace mg {
namespace {

// On a diatonic harp the major triad blows, the other scale notes draw.
// Leave chromatic passing tones unclassified.
int airDirection(float key, int tonic) {
    switch (mod((int)key - tonic, 12)) {
        case 0: case 4: case 7: return 1;
        case 2: case 5: case 9: case 11: return -1;
        default: return 0;
    }
}

void phrase(Performance& music, Player& player) {
    const auto& line = player.notes;
    const auto& patch = *player.patch;
    const std::string_view id = patch.id, family = patch.fam;
    const bool bowed = family == "strings" || id == "contrabass" || id == "cellos_bass";
    const bool spiccato = id == "strings_spic", pizzicato = id == "strings_pizz";
    const bool sax = family == "sax", brass = family == "brass", harp = id == "harmonica";
    const bool bellows = id == "accordion";
    if (!bowed && !sax && !brass && !harp && !bellows && family != "wind") return;

    const float beatMs = music.beatMs;
    const bool clipped = spiccato || pizzicato || id == "brass_stab";
    const bool cadence = music.ending || music.info.bar % 4 == 3;
    const bool solo = patch.mono && !clipped;
    const bool cantabile = music.spec.produced && solo && !harp && !bellows &&
                           (bowed || sax || family == "wind" || brass);
    // Cross harp for blues, relative major for natural minor.
    const int harpKey = music.info.key + (player.style == "blues" || music.info.mode == Blues ? 5 :
                                        music.info.mode == Aeolian || music.info.mode == MinorPenta ? 3 : 0);
    const auto* previous = player.previous;
    NoteOut* local = nullptr;
    float strokeMs = previous ? previous->dur * beatMs : 0;
    float airMs = strokeMs;
    bool down = true;

    for (size_t i = 0; i < line.size();) {
        size_t end = i + 1;
        while (end < line.size() && line[end]->beat - line[i]->beat < 0.001f) ++end;
        auto& top = *line[end - 1];
        const bool single = end == i + 1;
        const auto* next = end < line.size() ? line[end] : nullptr;
        const float space = std::max(0.02f, (next ? next->beat : music.beats) - top.beat);
        const float duration = top.dur * beatMs;
        const float delta = previous ? top.key - previous->key : 0;
        const float leap = std::fabs(delta);
        const float rest = previous ? (top.beat - previous->beat - previous->dur) * beatMs : 1000.f;
        const bool fresh = rest > 145 || !previous;
        const bool strong = top.beat < 0.01f || (music.beats == 4 && std::fabs(top.beat - 2) < 0.01f) ||
                            (music.info.metre == 6 && std::fabs(top.beat - 1.5f) < 0.01f);
        const bool accent = strong && (!previous || top.vel >= previous->vel - 0.04f);
        const bool reverse = harp && previous && airDirection(previous->key, harpKey) * airDirection(top.key, harpKey) < 0;
        if (fresh || reverse) airMs = 0;
        airMs += duration * lerp(0.7f, 1.25f, top.vel);

        // A loud stroke spends more of the bow. At a strong beat, or
        // after a leap or repeated pitch, start a new stroke / tongue.
        const bool phrase = cantabile && top.ch / 2 == CLead && !strong && duration > 110;
        bool join = solo && single && previous && leap >= 1 && leap <= (brass ? 3 : 5) && !reverse &&
                    rest <= std::min(phrase ? 123.f : 85.f, previous->dur * beatMs * (phrase ? 0.57f : 0.42f)) &&
                    !(accent && previous->dur > 0.32f) && top.vel <= previous->vel + 0.19f;
        if (bowed && strokeMs + duration > lerp(2400.f, 1250.f, top.vel)) join = false;
        if (!join) {
            const bool reset = spiccato && previous ? top.beat - previous->beat > 0.8f : fresh;
            down = reset || strong || !down;
            strokeMs = 0;
        }
        strokeMs += duration;
        if (join) {
            // A grace note needs enough attack to sound before its release.
            top.legato = ((bowed ? 0.94f : brass ? 0.65f : 0.86f) - 0.08f * (leap - 1)) * clamp01(duration / 110.f);
            // Finger changes within the same stroke share its pulse.
            top.ms = lerp(top.ms, previous->ms, 0.38f);
        }
        if (solo && single && local) {
            // Keep the written harmony cutoffs in the accompaniment.
            // Rearticulation needs a short stop, especially on one pitch.
            const float distance = top.beat - local->beat;
            if (join && top.ch / 2 == CLead) {
                local->dur = distance;
            } else if (!join) {
                float stop = (reverse ? 42.f : leap < 1 ? 36.f : bowed ? 20.f : 26.f) + local->ms - top.ms;
                local->dur = std::min(local->dur, std::max(distance * 0.64f, distance - stop / beatMs));
            }
        }

        // Breathe at a phrase break, or after a long uninterrupted line
        // at the two-bar turn. Keep written ties across the bar intact.
        const bool atTurn = !next && music.info.bar % 2 == 1;
        const bool inhale = cantabile && atTurn && top.ch / 2 == CLead &&
                            (airMs > (id == "flute" ? 850.f : 1200.f) || duration > 420.f);
        const bool breathe = !bowed && !bellows && !clipped && !next && music.info.section != 'e' &&
                             top.dur <= space + 0.01f &&
                             (cadence || inhale || (atTurn && airMs > (id == "flute" ? 1700 : 2400)));
        const bool relax = breathe || (!next && cadence) || (space - top.dur) * beatMs > 160;
        const bool summit = single && previous && next && delta > 0 && top.key > next->key && !fresh;
        float attack = 1.f;
        if (bowed) {
            if (pizzicato) attack = strong ? 1.06f : 0.96f;
            else if (!join) attack = down ? 1.055f : 0.94f;
        } else if (brass && (clipped || duration < 220)) attack = accent ? 1.10f : 0.97f;
        else if (fresh || reverse) attack = 1.04f;
        if (summit) attack *= 1.07f;
        else if (join && delta < 0) attack *= 0.96f;
        if (cantabile && single) {
            if (relax) attack *= breathe ? 0.88f : 0.94f;
            else if (!strong && !summit && !fresh) attack *= join ? 0.93f : 0.96f;
            if (previous && leap < 1.f && !accent && !fresh) {
                attack *= 0.93f;
                top.dur = std::min(top.dur, space * 0.82f);
            }
            if (top.key > 72) attack *= 1.f - 0.09f * clamp01((top.key - 72.f) / 10.f);
        }

        // The chord has a single bellows or section cue. Retain the
        // relative balance of the voices and the player's shared timing.
        float cue = 0;
        for (size_t k = i; k < end; ++k) cue += line[k]->ms;
        cue /= (float)(end - i);
        for (size_t k = i; k < end; ++k) {
            auto& n = *line[k];
            n.ms = lerp(n.ms, cue, bellows ? 0.9f : 0.44f);
            if (music.spec.produced && !bellows && (player.style == "classical" || player.style == "baroque" ||
                                                    player.style == "film")) {
                // Stagger the release across the desks. Keep true ties and
                // ornamental notes intact, and let the upper voice lead.
                float place = float(k - i + 1) / float(end - i + 1);
                n.ms += 13.f * (0.54f - place);
                if (n.dur <= space && n.dur * beatMs > 160) {
                    float lift = n.ch / 2 == CLead ? 0.f : bowed ? 24.f : 43.f;
                    n.dur -= (lift + 16.f * (1 - place)) / beatMs;
                }
                if (player.style == "film" && !solo && n.key < 59) n.vel *= 0.92f;
            }
            n.vel = clamp01(n.vel * attack);
            n.slide = 0;
            if (bellows && music.spec.produced) {
                // One change of bellows direction per group, shared by
                // the reeds. Push into a long chord, ease the short
                // offbeats and release the fingers before reversing.
                bool backing = n.ch/2 != CLead;
                bool push = (music.info.bar + int(n.beat/2)) % 2 == 0;
                float pressure = strong ? (push ? 0.96f : 0.91f) : (push ? 0.86f : 0.79f);
                n.vel *= backing ? pressure : 0.95f + 0.04f*(push ? 1.f : -1.f);
                if (backing && n.dur <= space+0.01f) {
                    float reach = strong ? (push ? 1.15f : 0.93f) : (push ? 0.94f : 0.78f);
                    n.dur = std::min(n.dur*reach, space * 0.93f);
                }
                n.legato = backing ? (strong && push ? 0.17f : 0.44f) : fresh ? 0.12f : 0.51f;
                n.swell = (push && strong && !relax) ? 0.35f : (relax ? -0.48f : -0.25f);
                n.arc = clamp01(n.dur*beatMs/420.f) * (strong ? 0.76f : 0.56f);
                continue;
            }
            if (clipped) {
                n.swell = 0;
                if (!pizzicato) {
                    const float gate = spiccato ? (down ? 172.f : 135.f) : (accent ? 220.f : 165.f);
                    n.dur = std::min(n.dur, std::max(0.02f, std::min(gate / beatMs, space * 0.8f)));
                }
                continue;
            }

            // Restrained position shift on an exposed bowed interval.
            // Reeds can scoop into a sustained target from below.
            if (join && bowed && leap >= 3 && duration > 340 && (id == "violin" || id == "cello")) {
                n.slide = -0.055f * delta;
                n.slideTime = 0.08f;
            } else if (single && (sax || harp) && duration > 320 && delta > 0 && leap <= 4 && !fresh &&
                       (summit || relax || reverse)) {
                n.slide = harp ? -0.38f : -0.23f;
                n.slideTime = harp ? 0.12f : 0.095f;
            }

            if (breathe && n.dur <= space + 0.01f) {
                float pause = inhale ? (brass ? 202.f : 245.f) : brass ? 155.f : harp ? 95.f : 175.f;
                n.dur = std::min(n.dur, std::max(n.dur * 0.48f, space - pause / beatMs));
            }
            const float held = clamp01((n.dur * beatMs - 165.f) / 590.f);
            n.arc = held * (bowed ? 0.68f : bellows ? 0.75f : brass ? 0.37f : 0.54f);
            if (cantabile && single && (relax || duration > 310.f))
                n.arc = std::max(n.arc, clamp01((duration - 110.f)/410.f) * (relax ? 0.88f : 0.62f));
            if (relax) n.swell = std::min(n.swell, -(breathe ? 0.32f : 0.19f) * held);
            else if (music.spec.produced && single && harp && duration > 260.f) {
                if (!fresh && !reverse) n.legato = std::max(n.legato, 0.47f);
                n.swell = (reverse || strong) ? 0.24f : -0.29f;
                if (player.style == "blues" && duration > 380 && !n.slide && !strong) {
                    n.slide = -0.48f;
                    n.slideTime = 0.16f;
                }
            }
            else if (bellows) n.swell = held * (music.info.bar % 2 ? -0.16f : 0.22f);
            else if (join) n.swell = held * (delta > 0 ? 0.14f : -0.11f);
            else if (n.swell == 0 && bowed) n.swell = held * (down ? 0.15f : -0.10f);
        }
        local = single ? &top : nullptr;
        previous = &top;
        i = end;
    }
}

} // namespace

void playBows(Performance& music) {
    for (auto& player : music.part) {
        if (!player.patch || player.notes.empty()) continue;
        if (player.patch->kind == Kind::Sample) phrase(music, player);
        if (player.patch->kind != Kind::Choir || std::string_view(player.patch->id) == "talkbox") continue;
        // The ensemble swells together on held vowels. Only the solo
        // singer needs a clear gap at the turn of a phrase.
        for (auto* note : player.notes) {
            note->arc = 0.58f * clamp01(note->dur * music.beatMs / 700.f);
            if ((music.ending || music.info.bar % 4 == 3) && note->beat + note->dur <= music.beats &&
                note->beat + note->dur > music.beats - 0.45f && music.info.section != 'e') {
                note->swell = -0.29f;
                if (player.patch->mono)
                    note->dur = std::min(note->dur, std::max(0.60f * note->dur,
                                          music.beats - note->beat - 150.f / music.beatMs));
            }
        }
    }
}

} // namespace mg
