// A pianist can play a song written in another style. Keep the two hands
// in separate registers, with one pedal change at each change of harmony.
#include "compose.h"

namespace mg {

int Composer::melodyStyle() const {
    if (generation >= StyleGeneration && !spec.locked[BandLead] && spec.tune >= 0)
        return spec.tune;
    if (spec.pianoPop && !spec.locked[BandLead] && spec.src[RLead] == styleIndex("piano"))
        return styleIndex("pop");
    return spec.src[RLead];
}

void Composer::stagePiano() {
    const auto& s = form[sec];
    const int piano = styleIndex("piano");
    if (spec.src[RComp] == piano) layer[RComp] = 1;
    if (spec.src[RLead] == piano && have.traits[Melody] < 0 && s.letter != 'u' && s.letter != 'o')
        layer[RLead] = 1;
    if (!spec.pianoPop) return;

    // Start at the keyboard. Introduce the rhythm section a phrase at a
    // time, and leave the opening of the bridge exposed again.
    bool exposed = s.letter == 'i' || s.letter == 'o' || (s.openingHook && bar < 4) ||
                   (s.letter == 'c' && bar < 4);
    bool verse = s.letter == 'a' && !s.turn && spec.pianoShare >= 0.25f;
    if (!spec.locked[BandDrums]) {
        if (exposed || (verse && bar < 4)) layer[RKick] = layer[RSnare] = layer[RHats] = 0;
        else if (verse && bar < 8) layer[RHats] = layer[RSnare] = 0;
    }
    if (!spec.locked[BandBass] && (exposed || (verse && bar < 4))) layer[RBass] = 0;
}

void Composer::pianoBacking(BarOut& o) {
    const auto& s = form[sec];
    const auto& chords = chordsAt(bar);
    const bool closing = s.letter == 'e' && bar >= s.bars - 2;
    if (closing && bar == s.bars - 1) return;
    const bool chorus = s.peak >= 0;
    const bool build = s.letter == 'p' || s.letter == 'u';
    const bool bass = layer[RBass] > 0;
    const bool sparse = spec.traits[Density] < 0.25f;
    const bool syncopate = have.rhythm == Syncopated || (have.rhythm != Steady && spec.pianoPop &&
        Rng(combine(pieceSeed, 180)).chance(0.75f - 0.4f * spec.pianoShare));
    const bool broad = !spec.pianoPop || spec.pianoShare > 0.7f;
    const float strength = 0.54f + 0.2f * intensity;
    for (size_t j = 0; j < chords.size(); ++j) {
        const auto& [start, c] = chords[j];
        const float end = closing ? 1.9f * beats : (j + 1 < chords.size() ? chords[j + 1].first : beats);
        const float len = end - start;
        if (len <= 0) continue;
        // A rolling bass, fifth and octave when alone. With a bassist,
        // voice the third and fifth in the middle of the keyboard.
        int root = 40 + mod(c.bass - 40, 12);
        int fifth = root + mod(c.root + c.fifth - root, 12);
        if (fifth == root) fifth = root + mod(c.root - root, 12);
        int third = 49 + mod(c.root + (c.third >= 0 ? c.third : 0) - 49, 12);
        int top = 49 + mod(c.root - 49, 12);
        if (top == root) top = fifth;
        if (bass) {
            root = 48 + mod(c.root - 48, 12);
            fifth = 48 + mod(c.root + c.fifth - 48, 12);
            top = fifth;
        }
        auto key = [&](float at, int pitch, float vel, float hold, float roll = 0) {
            if (at + 0.01f >= len) return;
            note(o, CComp, start + at, std::min(len - at, hold) * 0.96f, (float)pitch, strength * vel, roll);
        };
        auto pair = [&](float at, int low, int high, float vel, float hold) {
            key(at, std::min(low, high), vel, hold);
            if (high != low) key(at, std::max(low, high), vel * 0.89f, hold, 10);
        };
        if (closing) {
            pair(0, root, fifth, 0.95f, len);
            if (third != fifth && third != root) key(0.25f, third, 0.85f, len);
            continue;
        }
        // An arrangement follows the writer's vocabulary even when both
        // hands use the same acoustic piano recording.
        if (generation >= StyleGeneration && spec.tune >= 0 && !spec.locked[BandBacking]) {
            const Style& song = book()[spec.tune];
            if (song.family == "jazz") {
                int colour = c.seventh >= 0 ? 49 + mod(c.root + c.seventh - 49, 12) : fifth;
                // With a walking bass use compact third/seventh shells.
                // Answer the tune on swung upbeats and let the sound go.
                if (bass) pair(0, third, colour, 0.88f, 0.67f);
                else {
                    key(0, root, 1, 1.25f);
                    if (len > 2 && fifth != root) key(0, fifth, 0.76f, 0.67f, 10);
                }
                float reply = song.id == "bossa" ? 1.5f : (bar % 2 ? 0.5f : 1.f);
                if (len > 1 && !sparse) pair(reply, third, colour, 0.88f, 0.48f);
                if (len >= 3 && bar % 4 != 3) pair(song.id == "bossa" ? 2.f : 2.5f, third, colour, 0.77f, 0.42f);
                continue;
            }
            if (song.id == "metal" || song.id == "punk" || song.id == "rock") {
                // Short fifths answer the kick. Never trigger a second
                // copy of the bass guitar's low octave.
                pair(0, root, fifth, 1.08f, chorus ? 0.82f : 0.48f);
                for (float t = 0.5f; t < len; t += 0.5f) {
                    bool kick = std::any_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& n) {
                        return n.ch / 2 == CKick && std::fabs(n.beat - warp(start + t)) < 0.02f;
                    });
                    if (kick || t == 2) pair(t, root, fifth, 0.95f, 0.42f);
                    else if (!sparse && t != 3.5f && (chorus || t == 1.5f)) key(t, root, 0.75f, 0.23f);
                }
                continue;
            }
        }
        float pulse = metre == 6 ? 1.5f : 1.f;
        // In a two-hand pop arrangement the left thumb can suggest the
        // backbeat. Repeat the rhythm in pairs, then anticipate the
        // third beat just before the tune resolves.
        if (spec.pianoPop && !bass && !sparse && metre == 4 && len == 4 &&
            have.rhythm != Steady && (chorus || build || (s.letter == 'a' && !broad && bar%2))) {
            bool push = syncopate || bar%4 == 2;
            key(0, root, 1.01f, push ? 1.45f : 1.94f);
            if (chorus && broad) key(0.5f, fifth, 0.72f, 0.78f);
            pair(1, top, third, chorus ? 0.87f : 0.77f, push ? 0.39f : 0.64f);
            key(push ? 1.5f : 2.f, root, 0.90f, push ? 1.48f : 0.94f);
            if (push && chorus && bar%4 != 3) key(2.5f, fifth, 0.68f, 0.38f);
            pair(3, top, third, bar%4 == 3 ? 0.69f : 0.83f, 0.88f);
            continue;
        }
        if (chorus || build) {
            // The chorus trades flowing eighths for a firmer, wider
            // chord attack. The last return adds an answering upbeat.
            bool push = syncopate && len == 4 && !sparse;
            float next = push ? 1.5f : pulse;
            pair(0, root, bass ? third : fifth, 1.08f, next);
            for (float t = next; t < len - 0.01f; t += next) {
                if (sparse && t < len * 0.5f) continue;
                if (t == 2 && !bass) pair(t, root, fifth, 0.96f, next);
                else pair(t, top, third, 0.91f, next);
            }
            if (s.peak == 1 && !sparse && len == 4 && bar % 4 == 2)
                key(3.5f, bass ? root : fifth, 0.85f, 0.5f);
        } else {
            // Let the bass ring under the moving notes. Shorter phrases
            // follow each chord separately, including half-bar turnarounds.
            key(0, root, 1, std::min(2.5f, len));
            bool roll = !sparse && (broad || bar % 4 == 2 || s.turn > 0);
            if (roll) key(0.5f, fifth, 0.79f, 1.4f);
            key(pulse, third, 0.91f, pulse + 0.4f);
            if (roll && pulse == 1 && len > 2) key(1.5f, top, 0.77f, 0.95f);
            if (pulse == 1) {
                if (!sparse) key(2, bass ? root : fifth, 0.9f, 1.8f);
                if (roll && bar % 4 != 3) key(2.5f, third, 0.79f, 0.9f);
                key(3, top, 0.85f, 1.f);
                if (roll && bar % 4 < 2) key(3.5f, third, 0.74f, 0.5f);
            } else if (roll) key(2, top, 0.82f, 1.f);
        }
    }
}

// Repedal on the written harmony. A passing tone is released by the
// finger, while a chord tone can keep ringing until the pedal lifts.
void Composer::shapePiano(BarOut& o) {
    const auto& changes = chordsAt(bar);
    const int style = spec.tune >= 0 ? spec.tune : spec.src[RLead];
    if (style < 0) return;
    const auto& song = book()[style];
    const bool shortTouch = song.family == "jazz" || song.family == "groove" ||
                            song.family == "rock" || song.id == "baroque";
    const bool exposed = !layer[RKick] && !layer[RBass];
    const bool closing = form[sec].letter == 'e';
    const bool recital = spec.pianoPop || (!spec.blend && song.id == "piano");
    for (auto& n : o.notes) {
        int ch = n.ch / 2;
        if ((ch != CComp && ch != CLead) || slots[ch].bank != "piano") continue;
        bool left = ch == CComp;
        bool down = std::fabs(n.beat - std::round(n.beat)) < 0.01f;
        // A little weight at the top of the phrase. Keep both hands on
        // the same pulse and let the tune follow the bass by a few ms.
        n.ms = n.ms * 0.75f + (left ? -1.f : 5.f);
        n.vel = clampf(lerp(n.vel, left ? 0.55f : 0.67f, 0.12f) * (left && !down ? 0.94f : 1.f) +
            (left ? 0.f : 0.023f * std::sin(kPi * (bar % 4 + n.beat / beats) / 4)), 0.05f, 1.f);
        if (recital && exposed && !closing) {
            // Both hands lean into the second bar and settle at the end
            // of the reply. A repeated melody note has a lighter return.
            float phase = (bar%4 + n.beat / beats) * 0.25f;
            float arc = std::sin(kPi * phase);
            n.ms += 19.f * phase * phase - 8.f * arc;
            float touch = (left ? 0.86f : 0.90f) + 0.12f * arc;
            if (!left) {
                const NoteOut* prev = nullptr;
                for (const auto& other : o.notes)
                    if (other.ch == n.ch && other.beat < n.beat && (!prev || other.beat > prev->beat))
                        prev = &other;
                if (prev && prev->key == n.key && n.beat - prev->beat <= 1.f) touch *= 0.88f;
                if (!down && n.dur < 0.45f) touch *= 0.90f;
            }
            n.vel = clampf(n.vel * touch, 0.05f, 1.f);
            if (spec.pianoPop) {
                // Keep the low voice under a chord change. Ease off the
                // hammer on exposed treble accents so the last notes of
                // the previous phrase are still audible under them.
                if (left && n.key < 49) n.vel = lerp(n.vel, 0.65f, 0.21f);
                if (!left) {
                    float knee = 0.73f - 0.07f * clamp01((n.key - 69.f) / 12.f);
                    if (n.vel > knee) n.vel = knee + (n.vel - knee) * 0.42f;
                }
            }
        }
        if (shortTouch || closing || n.dur < 0.32f || n.beat + n.dur > beats) continue;
        const Chord* current = &changes.front().second;
        float lift = beats;
        for (const auto& [pos, chord] : changes) {
            if (warp(pos) <= n.beat + 0.001f) current = &chord;
            else { lift = warp(pos); break; }
        }
        if (!current->has((int)n.key)) continue;
        float spill = left ? (exposed ? 1.1f : 0.32f) : recital && exposed ? 0.55f : 0.19f;
        for (const auto& next : o.notes) {
            if (next.ch != n.ch || next.beat <= n.beat) continue;
            if (std::abs(next.key - n.key) <= 1 || (!left && std::abs(next.key - n.key) <= 2))
                lift = std::min(lift, next.beat);
        }
        if (bar % 4 == 3 && !closing) lift = std::min(lift, beats - 0.42f);
        n.dur = std::max(n.dur, std::min(lift - n.beat - 0.08f, n.dur + spill));
    }
}

} // namespace mg
