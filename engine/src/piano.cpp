// A pianist can play a song written in another style. Keep the two hands
// in separate registers, with one pedal change at each change of harmony.
#include "compose.h"

namespace mg {

int Composer::melodyStyle() const {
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
        float pulse = metre == 6 ? 1.5f : 1.f;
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

} // namespace mg
