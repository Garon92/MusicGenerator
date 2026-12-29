// Give the tune a clear register and let the other players answer it.
#include "compose.h"

namespace mg {

void Composer::arrangeBacking() {
    const auto& section = form[sec];
    const char letter = section.letter;
    const bool peak = letter == 'b' || letter == 'd';
    const bool answer = bar % 4 >= 2;
    const bool full = spec.traits[Density] >= 0.8f;
    if (!layer[RComp]) return;

    // Keep an identifying ostinato (trance, minimalism, film, ...) even
    // under the call. Other flourishes can take turns in two-bar phrases.
    const bool motif = layer[RArp] && styles()[spec.src[RArp]].sig[RArp] >= 0.7f;
    if (layer[RLead] && !full) {
        if (!answer || letter == 's') {
            layer[RComp2] = 0;
            if (!motif) layer[RArp] = 0;
        }
        if (!peak && !section.turn && !motif && layer[RPad]) layer[RArp] = 0;
    }
    if (layer[RComp2] && layer[RArp] && !(full && peak && answer)) {
        bool useArp = motif || (bar / 4 + section.turn + (int)peak) % 2 == 0;
        layer[useArp ? RComp2 : RArp] = 0;
    }
    if (letter == 'e' && bar >= section.bars - 2) layer[RComp2] = layer[RArp] = 0;
}

void Composer::fitEnsemble(BarOut& o) {
    // All the players have already swung their notes, so compare sounding
    // positions, not straight pattern steps. Preserve common tones.
    const auto& written = chordsAt(bar);
    const auto next = chordsAfter();
    auto release = [](NoteOut& n, float at, const Chord& chord) {
        if (at <= n.beat + 0.001f || n.beat + n.dur <= at || chord.has((int)n.key)) return;
        n.dur = (at - n.beat) * 0.94f;
    };
    for (auto& n : o.notes) {
        int ch = n.ch / 2;
        if (ch < CBass || ch > CStab || ch == CLead || ch == CPad) continue;
        for (auto& [at, chord] : written) release(n, warp(at), chord);
        if (n.beat + n.dur > beats)
            for (auto& [at, chord] : next) release(n, beats + warp(at), chord);
    }

    // Dynamics belong to the initial score. Each player can subsequently
    // substitute their own gestures with their own accents.
    if (std::any_of(o.notes.begin(), o.notes.end(), [](const auto& n) { return n.ch / 2 == CLead; })) {
        for (auto& n : o.notes) {
            int ch = n.ch / 2;
            if ((ch == CComp || ch == CComp2 || ch == CArp) && n.beat > 0 && n.dur >= 0.12f && n.dur < 1.f)
                n.vel *= 0.92f;
        }
    }
    if (generation < GenreGeneration) fitVoices(o);
}

void Composer::fitVoices(BarOut& o) {
    // Distinguish an intentional passing tone from two players sustaining
    // adjacent keys. Leave the melody intact and move the accompaniment.
    // The lead can be silent even in a section where its layer is enabled.
    std::vector<const NoteOut*> tune;
    for (auto& n : o.notes) {
        const int ch = n.ch / 2;
        if (ch < CBass || ch > CStab) continue;
        // A wide voicing or passing tone can exceed the range of a guest's
        // instrument. Keep its pitch class before checking for collisions.
        if (spec.produced && slots[ch].patch >= 0) {
            const auto& patch = patches()[slots[ch].patch];
            while (n.key < patch.lo) n.key += 12;
            while (n.key > patch.hi) n.key -= 12;
        }
        if (ch == CLead) tune.push_back(&n);
    }
    if (tune.empty()) return;
    const auto& written = chordsAt(bar);
    const auto next = chordsAfter();
    for (auto& n : o.notes) {
        int ch = n.ch / 2;
        if (ch < CComp || ch > CStab || ch == CLead || n.dur < 0.12f) continue;
        auto conflict = [&](int key) {
            float start = n.beat + n.dur;
            for (auto* l : tune) {
                float overlap = std::min(n.beat + n.dur, l->beat + l->dur) - std::max(n.beat, l->beat);
                if (overlap < 0.16f) continue;
                int gap = std::abs(key - (int)l->key);
                if (gap == 1 || gap == 13) start = std::min(start, l->beat);
            }
            return start;
        };
        int pitch = (int)n.key;
        float clash = conflict(pitch);
        if (clash >= n.beat + n.dur) continue;
        if (generation >= GenreGeneration && clash > n.beat + 0.28f) {
            // A late entrance only needs the backing player to lift off
            // before it. This preserves the attack and the chord shape.
            n.dur = clash - n.beat - 0.05f;
            continue;
        }
        if (ch == CCounter) { n.vel = 0; continue; }

        // Do not change the harmony or double a neighbouring voice. An
        // inner chord tone can rest if both octaves are occupied.
        const Patch& patch = patches()[slots[ch].patch];
        const bool fretted = generation >= StyleGeneration && patch.strum &&
                             std::string_view(patch.fam) == "guitar";
        int ceiling = patch.hi;
        if (spec.pianoShare && ch == CComp && spec.src[RComp] == styleIndex("piano") &&
            std::string_view(patch.fam) == "piano") ceiling = 60;
        auto occupied = [&](int k) {
            for (const auto& other : o.notes)
                if (&other != &n && other.ch == n.ch && other.beat == n.beat && other.vel && other.key == k) return true;
            return false;
        };
        int replacement = -1;
        for (int k : {pitch - 12, pitch + 12}) {
            // The guitarist has already chosen a fret and string for each
            // finger. Leave a clashing string out of the grip below.
            if (fretted) break;
            if (k >= std::max(48, patch.lo) && k <= std::min(79, ceiling) &&
                conflict(k) >= n.beat+n.dur && !occupied(k)) {
                replacement = k;
                break;
            }
        }
        if (replacement < 0) {
            bool chord = std::any_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& other) {
                return &other != &n && other.ch == n.ch && other.beat == n.beat && other.vel;
            });
            if (chord && (ch != CPad || generation >= GenreGeneration)) { n.vel = 0; continue; }
            // A guitarist can lift a finger, but changing a single
            // muted low string breaks its unison with the bassist.
            // An open drone string can be played more quietly but can't
            // be retuned to a third to accommodate a passing solo note.
            bool fixedDrone = !spec.blend && std::string_view(patch.id).starts_with("tanpura");
            // An unamplified, individually picked treble note is free
            // to move to a nearby chord tone. The hand position is
            // computed later in picking.cpp. Never displace the thumb,
            // a damped riff or a note in an already chosen grip.
            bool treble = generation >= GenreGeneration && !spec.blend &&
                          fretted && patch.amp == 0 && !n.mute && pitch >= 55;
            if (!fixedDrone && !chord && (ch != CPad || generation >= GenreGeneration) &&
                (!fretted || generation < GenreGeneration || treble)) {
                // A single broken-chord note can use a nearby chord tone
                // instead, provided it fits for its entire duration.
                uint16_t tones = written.front().second.mask();
                for (auto& [at, c] : written) {
                    if (warp(at) <= n.beat) tones = c.mask();
                    else if (warp(at) < n.beat + n.dur) tones &= c.mask();
                }
                if (n.beat + n.dur > beats) tones &= next[0].second.mask();
                for (int d : {-2, 2, -3, 3, -4, 4, -5, 5}) {
                    int k = pitch + d;
                    if ((tones >> mod(k, 12) & 1) && k >= patch.lo && k <= ceiling && conflict(k) >= n.beat+n.dur) {
                        replacement = k;
                        break;
                    }
                }
            }
        }
        if (replacement >= 0) n.key = (float)replacement;
        else n.vel *= 0.62f;
    }
    std::erase_if(o.notes, [](const NoteOut& n) { return n.vel == 0; });
}

} // namespace mg
