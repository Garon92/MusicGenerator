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

    // Distinguish an intentional passing tone from two players sustaining
    // adjacent keys. Leave the melody intact and move the accompaniment.
    // The lead can be silent even in a section where its layer is enabled.
    std::vector<const NoteOut*> tune;
    for (const auto& n : o.notes) if (n.ch / 2 == CLead) tune.push_back(&n);
    if (tune.empty()) return;
    for (auto& n : o.notes) {
        int ch = n.ch / 2;
        if (ch < CComp || ch > CStab || ch == CLead || n.dur < 0.12f) continue;
        // Lean back on the weaker attacks while the soloist has the floor.
        if ((ch == CComp || ch == CComp2 || ch == CArp) && n.beat > 0 && n.dur < 1.f)
            n.vel *= 0.92f;
        auto conflict = [&](int key) {
            for (auto* l : tune) {
                float overlap = std::min(n.beat + n.dur, l->beat + l->dur) - std::max(n.beat, l->beat);
                if (overlap < 0.16f) continue;
                int gap = std::abs(key - (int)l->key);
                if (gap == 1 || gap == 13) return true;
            }
            return false;
        };
        int pitch = (int)n.key;
        if (!conflict(pitch)) continue;
        if (ch == CCounter) { n.vel = 0; continue; }

        // Do not change the harmony or double a neighbouring voice. An
        // inner chord tone can rest if both octaves are occupied.
        const Patch& patch = patches()[slots[ch].patch];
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
            if (generation >= StyleGeneration && patch.strum && std::string_view(patch.fam) == "guitar") break;
            if (k >= std::max(48, patch.lo) && k <= std::min(79, ceiling) && !conflict(k) && !occupied(k)) {
                replacement = k;
                break;
            }
        }
        if (replacement < 0) {
            bool chord = std::any_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& other) {
                return &other != &n && other.ch == n.ch && other.beat == n.beat && other.vel;
            });
            if (chord && ch != CPad) { n.vel = 0; continue; }
            if (!chord && ch != CPad) {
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
                    if ((tones >> mod(k, 12) & 1) && k >= patch.lo && k <= ceiling && !conflict(k)) {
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
